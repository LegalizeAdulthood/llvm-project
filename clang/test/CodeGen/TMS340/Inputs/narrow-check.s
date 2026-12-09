        .def _seed_narrow, _disturb_field, MID_F1
        .ref _schar, _uchar
        .text

; Put canaries in the padding following each word-aligned byte.
_seed_narrow:
        MOVI 165,A8,W
        MOVB A8,@_schar+8
        MOVB A8,@_uchar+8
        SETF 5,1,0
        RETS 0

; Record FE1/FS1 from the caller, then replace FE0/FS0.
_disturb_field:
        GETST A8
        ANDI 0fc0h,A8
        MOVE A8,@MID_F1,1
        SETF 3,1,0
        RETS 0

        .data
MID_F1:
        .long -1
        .end
