 ; Native SimCity E1.12 EGC backend; appended at raw43AA0h, ORG0.
 ; Runtime import segments derive fromCS, so this blob has no MZ relocations.
bits 16
    cpu 8086
%include "compat.inc"
org 0
[map all]
%include "branches.inc"
%include "build_id.inc"
 ; Font8 occupies the guarded, unused original CGA code at raw A1Bh.
%define EGC_FONT8_SEGMENT_DELTA 0431Eh
%define EGC_FONT14_SEGMENT_DELTA 0431Eh
init_code_start:
%include "init.inc"
init_code_end:
cache_code_start:
%include "cache.inc"
cache_code_end:
layout_code_start:
%include "layout.inc"
layout_code_end:
primitive_code_start:
%include "primitives.inc"
primitive_code_end:
tile_code_start:
%include "tile.inc"
cursor_code_start:
%include "cursor.inc"
cursor_code_end:
overview_code_start:
%include "overview.inc"
overview_code_end:
maptile_code_start:
%include "maptile.inc"
maptile_code_end:
sprite_code_start:
%include "sprite.inc"
sprite_code_end:
animation_code_start:
%include "animation.inc"
animation_code_end:
lzss_code_start:
%include "lzss.inc"
lzss_code_end:
cursor_defer_code_start:
%include "cursor_defer.inc"
cursor_defer_code_end:
backend_code_end:
align 2
game_ds: dw 0
graphics_seg: dw 0
clip_seg: dw 0
tile_ready: dw 0
map_batch_ready: db 0
layout_initialized: db 0
animation_state_begin:
animation_phase: db 0
animation_rejected: db 0
align 2
animation_count: dw 0
animation_dirty_count: dw 0
 ; Each admitted actor: cache segment, first offset, row count, column count.
animation_dirty_spans: times 56 db 0
 ; 40 columns x 24 rows, five bytes per row; guarded word writes at right edge.
animation_coverage: times 128 db 0
animation_union_x1: dw 0FFFFh
animation_union_y1: dw 0FFFFh
animation_union_x2: dw 0
animation_union_y2: dw 0
animation_map_ptr: dw 01A8h,0
animation_sprite_ptr: dw 0Ch,0
animation_descriptors: times 140 db 0
animation_tile_buffer: times 128 db 0
animation_state_end:
align 2
tile_index: times 3840 dw 0
cache_page_count: dw 0
cache_page_raw_ptrs: times 60 dd 0
cache_page_segments: times 60 dw 0
cache_page_bytes: times 60 dw 0
cache_hash_raw_ptr: dd 0
cache_hash_segment: dw 0
cache_replacement_raw_ptr: dd 0
cache_unique_count: dw 0
cache_page_used: dw 0
cache_compact_bytes: dw 0
cache_compact_old_segment: dw 0
cache_compact_new_segment: dw 0
cache_piece: times 32 db 0
malloc_ptr: dw 07A4h,0
free_ptr: dw 07AAh,0
stream_ptr: dw 01AAh,0
resident_handle: dw 0
load_plane: dw 0
load_tile: dw 0
font8_off: dw font8_data
font14_off: dw font14_data
egc_rows: times EGC_PHYSICAL_HEIGHT dw 0
 ; Loader input is live only while tile_ready=0; tile callbacks then return.
 ; Completed loading enables runtime fallback use of the same 128 bytes.
tile_input:
tile_fallback_buffer: times 128 db 0
palette_record: db 4
    times 16 db 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
 ; EGA6-bit RGB -> nearest canonical RGBI squared-distance. Equal-distance
 ; ties avoidblack for nonzero EGA codes, then preferlowerphysicalindex.
 ; Exception24h maps to bright red12: nearest RGB collapses04h/24h, which
 ; are the original confirmation-button text/background. Preserve UI contrast.
ega_to_rgbi:
    db 0,1,2,3,4,5,6,7,1,1,2,3,4,5,7,7
    db 2,1,2,3,6,5,10,7,8,9,10,11,6,9,10,11
    db 4,1,2,3,12,5,6,7,8,9,8,9,12,13,12,13
    db 6,8,10,10,6,12,14,14,8,9,10,11,12,13,14,15
resident_name: db 'DEBDRIVE',0
failure_message: db 13,10,'SCEGC: native EGC initialization failed. [stage '
failure_stage: db 'R'
    db '] Check DEBDRIVE, memory and CEGADAT.',13,10,'$'
backend_build_id: db NATIVE_BUILD_ID,0
align 2
font8_data equ 011Bh              ; offset in original graphics segment (CS-431Ah)
font14_data equ 091Bh             ; adjacent guarded original alternate-mode code
%include "cursor_defer_data.inc"
m24_literal_0: dw 0FF0Fh
m24_literal_1: dw 16
m24_literal_2: dw 24
m24_literal_3: dw 0F2Ah
m24_literal_4: dw tile_input
m24_literal_5: dw (EGC_LOGICAL_HEIGHT-350)
m24_literal_6: dw 0
m24_literal_7: dw 3
m24_literal_8: dw tile_fallback_buffer
backend_image_end:
