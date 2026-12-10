        .def _probe_record
        .ref _board, _payload, _updater, _update, _highptr
        .text
_probe_record:
        MOVE @_board+120,A8,1
        CMPI 200,A8,W
        JRNE BAD
        MOVE @_board+152,A8,1
        CMPI _payload+40,A8,L
        JRNE BAD
        MOVE @_board+200,A8,1
        CMPI _payload+56,A8,L
        JRNE BAD
        MOVE @_board+232,A8,1
        CMPI 0,A8,W
        JRNE BAD
        MOVE @_updater,A8,1
        CMPI _update,A8,L
        JRNE BAD
        MOVE @_highptr,A8,1
        CMPI 0F0000005h,A8,L
        JRNE BAD
        MOVK 1,A8
        RETS 0
BAD:
        MOVI 0,A8,W
        RETS 0
        .end
