"""Check TI instruction forms against the MC fixtures and TableGen."""

import collections
import json
from pathlib import Path
import re
import subprocess
import sys

ENCODING = r"encoding: \[((?:0x[0-9a-f]{2},?)+)\]"
SHOW_INST = re.compile(
    r"^[ \t]*(\S[^;\n]*?)\s*;\s*" + ENCODING + r"\n[ \t]*; <MCInst #\d+ (\w+)",
    re.MULTILINE,
)


def llvm_mc(mc, cpu, *args, source=None):
    return subprocess.run(
        [mc, "-triple=tms340", f"-mcpu=tms340{cpu}", *args],
        input=source,
        capture_output=True,
        text=True,
        encoding="utf-8",
    )


def checked_output(process, description):
    if process.returncode:
        raise ValueError(f"{description} failed:\n{process.stderr}")
    return process.stdout


def emit(mc, cpu, *args, source=None):
    output = checked_output(
        llvm_mc(mc, cpu, "-show-encoding", "-show-inst", *args, source=source),
        f"TMS340{cpu} assembly",
    )
    return SHOW_INST.findall(output)


def tablegen_records(path):
    data = json.loads(path.read_text(encoding="utf-8"))
    records = {}
    for record in data["!instanceof"]["Instruction"]:
        fields = data[record]
        if fields["Namespace"] != "TMS340":
            continue
        if fields["isPseudo"] and fields["isCodeGenOnly"]:
            continue
        predicates = {predicate["def"] for predicate in fields["Predicates"]}
        cpus = {"10", "20"}
        if "HasTMS34020" in predicates:
            cpus.remove("10")
        if "NoTMS34020" in predicates:
            cpus.remove("20")
        records[record] = cpus
    return records


def read_inventory(fixtures, path):
    sources = collections.defaultdict(dict)
    records = collections.defaultdict(set)
    for line in path.read_text(encoding="ascii").splitlines():
        if not line or line.startswith("#"):
            continue
        cpu_list, command, form, record_list = line.split("|")
        fixture, *options = command.split()
        for cpu in cpu_list.strip().split("/"):
            source = (fixtures / f"{fixture}.s", tuple(options))
            cases = sources[cpu].setdefault(source, {})
            for record in record_list.split():
                if cpu in records[record]:
                    raise ValueError(f"duplicate entry for {record} on TMS340{cpu}")
                records[record].add(cpu)
                cases[record] = form.strip()
    return records, sources


def fixture_cases(mc, cpu, source, options, records):
    text = source.read_text(encoding="utf-8")
    expected = set(re.findall(ENCODING, text))
    found = {}
    for syntax, encoding, record in emit(mc, cpu, *options, str(source)):
        if record in records and encoding in expected:
            found.setdefault(record, (syntax.strip(), encoding, record))
    for record in sorted(records.keys() - found.keys()):
        raise ValueError(
            f"{source.name} lacks an expected encoding for {records[record]} "
            f"({record}) on TMS340{cpu}"
        )
    return found


def raw_bytes(cases):
    return "".join(
        encoding.replace("0x", "").replace(",", " ") + "\n"
        for _, encoding, _ in cases
    )


def check_round_trips(mc, cpu, cases):
    decoded = llvm_mc(
        mc, cpu, "-disassemble", "--hex", "-show-encoding", "-show-inst",
        source=raw_bytes(cases),
    )
    output = checked_output(decoded, f"TMS340{cpu} disassembly")
    if decoded.stderr:
        raise ValueError(f"TMS340{cpu} disassembly:\n{decoded.stderr}")
    printed = SHOW_INST.findall(output)
    assembly = "\n".join(syntax for syntax, _, _ in printed) + "\n"
    for operation, actual in (("disassembly", printed),
                              ("reassembly", emit(mc, cpu, source=assembly))):
        if len(actual) != len(cases):
            raise ValueError(
                f"TMS340{cpu} {operation} yielded {len(actual)} of {len(cases)} forms"
            )
        for expected, observed in zip(cases, actual):
            if expected != observed:
                raise ValueError(f"TMS340{cpu} {operation}: {expected} != {observed}")


def check_rejected_operands(mc, cpu, lines):
    failures = llvm_mc(mc, cpu, source="\n".join(lines) + "\n")
    actual = set(re.findall(r"^<stdin>:(\d+):\d+: error:", failures.stderr, re.M))
    for index, line in enumerate(lines, 1):
        if str(index) not in actual:
            raise ValueError(f"TMS340{cpu} accepted {line!r}:\n{failures.stderr}")


def main(mc, td, inventory):
    records, sources = read_inventory(inventory.parent.parent, inventory)
    definitions = tablegen_records(td)
    for record in sorted(records.keys() | definitions.keys()):
        if records.get(record) != definitions.get(record):
            raise ValueError(
                f"{record}: TI inventory CPUs {sorted(records.get(record, ()))} "
                f"differ from TableGen CPUs {sorted(definitions.get(record, ()))}"
            )

    for cpu, fixtures in sorted(sources.items()):
        cases = {}
        for (source, options), forms in fixtures.items():
            cases.update(fixture_cases(mc, cpu, source, options, forms))
        check_round_trips(mc, cpu, list(cases.values()))
        check_rejected_operands(
            mc, cpu, [f'{syntax}, "invalid"' for syntax, _, _ in cases.values()]
        )

        other_cpu = "10" if cpu == "20" else "20"
        exclusive = [
            case for record, case in cases.items() if other_cpu not in records[record]
        ]
        check_rejected_operands(mc, other_cpu, [case[0] for case in exclusive])
        for case in exclusive:
            # EMU 0 and the operandless EMU share an encoding.
            if case[2] in ("EMU10", "EMU20") and case[1] == "0x00,0x01":
                continue
            decoded = llvm_mc(
                mc, other_cpu, "-disassemble", "--hex", source=raw_bytes([case])
            )
            if not decoded.stderr.startswith(
                "<stdin>:1:1: warning: invalid instruction encoding"
            ):
                raise ValueError(
                    f"TMS340{other_cpu} decoded {case[2]} ({case[1]}): {decoded.stdout}"
                )


if __name__ == "__main__":
    try:
        main(sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3]))
    except ValueError as error:
        sys.exit(str(error))
