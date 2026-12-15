; Native TI-OS keyboard/menu/token bridge. Routine addresses and extended-list
; workaround follow CEdev v15 gettokeninput.src (bundled upstream source).
; Return a control key below 0x10000, or 0x10000 | encoded TI token.
.assume adl=1
.section .text._native_read_key
.global _native_read_key
.type _native_read_key, @function
_native_read_key:
 push ix
 xor a, a
 ld (_native_menu_redraw), a
 ld iy, 0xD00080
.L.key:
 ld a, (_native_menu_redraw)
 or a, a
 jr nz, .L.oldhook
 ; Preserve any pre-existing GetCSC hook by leaving it entirely untouched.
 bit 0, (iy+0x34)
 jr nz, .L.oldhook
 ld hl, (0xD025DE) ; inactive GetCSC hook pointer must also be restored
 ld (_native_saved_csc_hook), hl
 ld a, 1
 ld (_native_owns_csc_hook), a
 call _mp_cursor_start
 ld iy, 0xD00080
 ld hl, .L.idle_hook
 call 0x0213E0 ; SetGetCSCHook (public CE equate)
 call 0x020D8C ; GetKey, including OS shift/repeat processing
 push af
 call _native_cleanup_hook
 call _mp_cursor_stop
 ld iy, 0xD00080
 pop af
 jr .L.gotkey
.L.oldhook:
 call 0x020D8C ; GetKey
.L.gotkey:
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
 jr nz, .L.menukey
.L.redraw:
 xor a, a
.L.control:
 ld hl, 0
 ld l, a
 pop ix
 ret
.L.menukey:
 ld a, 1
 ld (_native_menu_redraw), a
 jp .L.key


; Community-documented GetCSC ABI: 1A before scan, 1B after, B=scancode.
; Keep OS input processing unchanged. The hook is removed before PullDownChk
; can enter a menu, and exists only while this program's C state is live.
.L.idle_hook:
 .db 0x83
 cp a, 0x1B
 ret nz
 push af
 push bc
 push de
 push hl
 push ix
 push iy
 call _mp_cursor_tick
 pop iy
 pop ix
 pop hl
 pop de
 pop bc
 pop af
 ld a, b
 cp a, 0xFF ; NZ, with the original scancode still in A
 ret

.section .text._native_cleanup_hook
.global _native_cleanup_hook
.type _native_cleanup_hook, @function
_native_cleanup_hook:
 ld a, (_native_owns_csc_hook)
 or a, a
 ret z
 ld iy, 0xD00080
 call 0x0213E4 ; ClrGetKeyHook (GetCSC, not RawKey)
 ld hl, (_native_saved_csc_hook)
 ld (0xD025DE), hl
 xor a, a
 ld (_native_owns_csc_hook), a
 ret
