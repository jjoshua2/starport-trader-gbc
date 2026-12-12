"""Real-ROM ending panel checks shared by the existing legal career replays."""
def check_ending_art(p, kind):
    attrs = tuple(bytes(p.memory[1,0x9800+32*y:0x9800+32*y+20]) for y in range(18))

    assert all(not any(attrs[y]) for y in range(8,17)),attrs
    assert attrs[17] == bytes([5])*20, attrs[17]
    footer = bytes(p.memory[0,0x9a20:0x9a34])
    assert footer == bytes([95,0])+bytes(ord(c)-32 for c in "Rankings   ")+bytes([96,0])+bytes(ord(c)-32 for c in "Title"), footer
    if kind == "utopia":
        from emulator_moon_finale_review import check_background
        assert not p.memory[0xff40] & 2, "Descent sprites on the career result"
        check_background(p, "moon_summary", 8)
        return p.screen.image.convert("RGB").crop((0,0,160,64)).tobytes()
    if kind in ("defeat","retire"):
        assert all(9<=a<=13 for row in attrs[:8] for a in row)
        scene=p.screen.image.convert("RGB").crop((0,0,160,64))
        assert len(scene.getcolors())>=7
        assert len({scene.crop((x,y,x+8,y+8)).tobytes()
                    for y in range(0,64,8) for x in range(0,160,8)})>=80
        return scene.tobytes()
    assert all(attrs[y] == bytes([0])+bytes([14])*18+bytes([0]) for y in range(2,8)),attrs
    pixels = p.screen.image.convert("RGB").crop((8,16,152,64))
    colors = pixels.getcolors()
    assert len(colors)==4,colors
    _,bright=max(colors,key=lambda item:sum(item[1]))
    r,g,b=bright
    if kind=="moon":
        assert r>g>b,colors
    elif kind=="defeat":
        assert r>g>b,colors
    else:
        assert g>r and b>r,colors
    # The result is not a flat color panel: original tiles have distinct patterns.
    assert len({pixels.crop((x,y,x+8,y+8)).tobytes()
                for y in range(0,48,8) for x in range(0,144,8)})>=20
    return pixels.tobytes()
