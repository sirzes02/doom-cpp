# Roadmap

Every file of `reference/DOOM/linuxdoom-1.10/`, in the order we port it: each phase only needs the ones before it.
Mark a file when its C++ version and tests are done. Names in `src/` may change when we reach them.

## Phase 1: foundations

Small files with no dependencies. At the end: the arithmetic of the whole game.

- [x] `m_fixed` → `src/math/Fixed`: 16.16 fixed-point numbers
- [x] `doomtype.h`: `byte`, `boolean`, `MAXINT`: read only, standard C++ types replace it
- [x] `m_random` → `src/math/Random`: the 256-value random table
- [x] `m_bbox` → `src/math/BoundingBox`
- [x] `tables` → `src/math/Angle`, `src/math/Tables`: angles and sine, tangent tables
- [x] `m_argv` → `src/app/Arguments`
- [x] `m_swap` → `src/wad/ByteOrder`: little-endian data

## Phase 2: the WAD file

At the end: a program that lists the contents of `doom1.wad`.

- [x] `z_zone`: read only, replaced by RAII (docs/adr/0002)
- [ ] `w_wad` → `src/wad/WadFile`: reads one WAD; several at once (`-file`) are missing, for when there is a window
- [ ] `doomdata.h` → `src/wad/MapFormat`: vertexes and lines are done; the other lumps come in phase 5

## Phase 3: pictures

At the end: the title screen saved as an image file.

- [ ] `v_video` → `src/video/Screen`, `src/video/Palette`: patches and palettes are done; gamma correction, flipped
  patches and block copies come when something uses them
- [ ] `doomdef`, `doomstat`: split between the files that use each part

## Phase 4: window and input

At the end: the title screen in a window. Adds SDL3 to the `Brewfile`.

- [x] `i_video` → `src/platform/Window`
- [x] `i_system`, `i_main` → `src/app/TicCounter`, `main.cc`: the standard library does the rest
- [x] `d_event.h` → `src/app/Event`, `src/app/Keyboard`: the mouse comes with the player, in phase 6

## Phase 5: the renderer

At the end: walking through E1M1 in 3D, without collisions.

- [ ] `r_defs.h`, `r_state.h`, `r_local.h`, `d_textur.h` → `src/play/Map` for the map, the rest in `src/render/`
- [ ] `p_setup` → `src/play/MapLoader`: the block map, the reject table and the things are read in phase 6
- [x] `r_data` → `src/render/Textures`, `src/render/Posts`, `src/render/Flats`, `src/render/Lights`, `src/render/SpritePictures`
- [ ] `r_draw` → `src/render/Draw`: columns and spans
- [ ] `r_main` → `src/render/View`
- [x] `r_bsp` → `src/render/Bsp`, `src/render/ColumnClipper`, `src/render/Walls`
- [x] `r_segs` → `src/render/Walls`, `src/render/WallPieces`
- [x] `r_plane`, `r_sky` → `src/render/Planes`: floors, ceilings and sky
- [ ] `r_things` → `src/render/Sprites`

## Phase 6: the simulation

At the end: the game can be played.

- [x] `info` → `src/play/Info`: states and kinds of things
- [x] `d_think.h`, `p_tick` → `src/play/Thinker`, `src/play/Level`
- [ ] `d_ticcmd.h`, `d_player.h`, `d_items` → `src/play/Player`
- [ ] `p_local.h`, `p_mobj` → `src/play/MapObject`
- [ ] `p_maputl`, `p_map`, `p_sight` → `src/play/`: movement, collisions and line of sight
- [ ] `p_user`, `p_pspr` → `src/play/`: the player and the weapons
- [ ] `p_inter`, `p_enemy` → `src/play/`: damage, items and monsters
- [ ] `p_spec`, `p_doors`, `p_floor`, `p_ceilng`, `p_plats`, `p_lights`, `p_switch`, `p_telept` → `src/play/`

## Phase 7: the game around it

At the end: menus, status bar, levels one after another, saved games.

- [ ] `g_game`, `d_main` → `src/game/`
- [ ] `st_lib`, `st_stuff` → `src/ui/StatusBar`
- [ ] `hu_lib`, `hu_stuff` → `src/ui/Messages`
- [ ] `m_menu`, `m_misc`, `m_cheat` → `src/ui/`
- [ ] `d_englsh.h`, `d_french.h`, `dstrings` → `src/ui/Strings`
- [ ] `am_map` → `src/ui/Automap`
- [ ] `wi_stuff`, `f_finale`, `f_wipe` → `src/ui/`
- [ ] `p_saveg` → `src/game/SavedGame`

## Phase 8: sound and network

- [ ] `sounds`, `s_sound` → `src/sound/`
- [ ] `i_sound` → `src/platform/Audio`
- [ ] `d_net`, `i_net` → `src/net/`
