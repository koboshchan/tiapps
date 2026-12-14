; Native TI-OS keyboard/menu/token bridge. Routine addresses and extended-list
; workaround follow CEdev v15 gettokeninput.src (bundled upstream source).
; Return a control key below 0x10000, or 0x10000 | encoded TI token.
.assume adl=1
.section .text._native_read_key
.global _native_read_key
.type _native_read_key, @function
_native_read_key:
 push ix
 ld iy, 0xD00080
.L.key:
 call 0x0208B0 ; CursorOn
 call 0x020D8C ; GetKey
 push af
 call 0x0208A8 ; CursorOff
 pop af
 ld (_native_last_os_key), a
 call 0x0208BC ; PullDownChk
 jr c, .L.menu
 cp a, 0x10
 jr c, .L.control
 cp a, 0x40 ; Quit
 jr z, .L.control
 cp a, 0xB4 ; X,T,theta,n is a special OS key, not ConvKeyToTok input
 jr z, .L.x
 cp a, 0xF3
 jr c, .L.convert
 cp a, 0xFC
 jr nc, .L.convert
 sub a, 0x7C
 ld (0xD0058E), a
 ld a, 0xFE
.L.convert:
 call 0x020E40 ; ConvKeyToTok, D = prefix or zero, E = token
 ld hl, 0x10000
 ld l, e
 ld h, d
 pop ix
 ret
.L.x:
 ld hl, 0x10058 ; Cartesian X in both apps, independent of saved OS graph mode
 pop ix
 ret
.L.menu:
 ld a, (_native_last_os_key)
 cp a, 0x09 ; CLEAR after a menu needs a fresh editor redraw
 jr z, .L.redraw
 cp a, 0x40
 jr nz, .L.key
.L.redraw:
 xor a, a
.L.control:
 ld hl, 0
 ld l, a
 pop ix
 ret
