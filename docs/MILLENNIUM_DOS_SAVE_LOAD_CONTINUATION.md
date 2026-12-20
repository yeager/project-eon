# Millennium English DOS save-load continuation

The loader at $c91c calls $0596, which requests DOS function $3e
on the handle at CS:$da00. The wrapper restores DS and ES and returns.
The branch at $c91f does not test the DOS result.

After that return, $c91f reads the word at CS:$da43. Bit $40 sets
byte +1 of primary row 2 to $01. Bit $04 sets byte +1 of rows
4, 5 and 6 to $03, $86 and $86 respectively. Rows begin at
CS:$2aa6 with stride $1c. The branches converge at $c955, which
jumps to $9cdd.

The isolated post-close helper requires a caller-supplied returned
close handle matching CS:$da00, the exact English executable and
owned live code and accessed bytes. It applies the conditional writes
in one batch. The caller must establish that the close call returned.
The helper does not perform DOS I/O, establish the close result, or
execute the continuation at $9cdd.

The focused fixture covers all combinations of bits $40 and $04,
missing ownership and absent or mismatched close handles.
