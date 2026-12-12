import struct

def _member_symbols(body: bytes) -> list[str]:
    """Symbol names of one long-format (real i386 COFF) archive member."""
    if len(body) < 20 or struct.unpack_from("<H", body, 0)[0] != 0x014C:
        return []
    symoff = struct.unpack_from("<I", body, 8)[0]
    nsym = struct.unpack_from("<I", body, 12)[0]
    stroff = symoff + nsym * 18
    out, k = [], 0
    while k < nsym:
        o = symoff + k * 18
        if o + 18 > len(body):
            break
        raw = body[o:o + 8]
        zero, stro = struct.unpack("<II", raw)
        if zero == 0:
            try:
                nm = body[stroff + stro:body.index(b"\0", stroff + stro)] \
                    .decode("latin1")
            except ValueError:
                nm = ""
        else:
            nm = raw.rstrip(b"\0").decode("latin1", "replace")
        if nm:
            out.append(nm)
        k += 1 + body[o + 17]
    return out

def _coff_import_ordinal_and_imp(body: bytes) -> tuple[int | None, str | None]:
    """(ordinal, `__imp_` symbol) for one long-format import-library member.

    For an ORDINAL import the member's `.idata$4` ILT entry holds the ordinal
    with the high bit set (a by-name import instead carries a relocation to
    `.idata$6`), and the member defines the `__imp__...` symbol. That pairing
    is the library's OWN ordinal->decoration binding.
    """
    if len(body) < 20 or struct.unpack_from("<H", body, 0)[0] != 0x014C:
        return None, None
    nsec = struct.unpack_from("<H", body, 2)[0]
    optsz = struct.unpack_from("<H", body, 16)[0]
    ordinal = None
    for s in range(nsec):
        o = 20 + optsz + s * 40
        nm = body[o:o + 8].rstrip(b"\0").decode("latin1", "replace")
        rawsz, rawptr = struct.unpack_from("<II", body, o + 16)
        if nm == ".idata$4" and rawsz >= 4 and rawptr:
            v = struct.unpack_from("<I", body, rawptr)[0]
            if v & 0x80000000:
                ordinal = v & 0xFFFF
    imp = next((n for n in _member_symbols(body) if n.startswith("__imp_")), None)
    return ordinal, imp
