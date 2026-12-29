; sp.py asset: src/rooms/rooms.pal
; symbol: rooms_pal
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove rooms_pal rooms
; rooms_pal is the first byte of src/rooms/rooms.pal. No length is stored after the data.

SECTION BANK_22_L

PUBLIC _rooms_pal

_rooms_pal:
    BINARY "rooms.pal"
