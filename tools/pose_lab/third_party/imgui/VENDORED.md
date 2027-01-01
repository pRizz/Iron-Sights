# Dear ImGui 1.93.1

Unmodified files from <https://github.com/ocornut/imgui>, tag `v1.93.1`, MIT
(`LICENSE.txt`). Used only by Pose Lab builds (`-DGE_POSE_LAB=ON`, FORK-113),
which are never shipped.

- Source archive: `https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1.tar.gz`,
  sha256 `ab054563b427b32d3096a1bd975813d355aaabecfeb537f13cfda9d1dedfe2af`
  as downloaded on 2026-12-03.
- From its root: `LICENSE.txt`, `imconfig.h`, `imgui.cpp`, `imgui.h`,
  `imgui_draw.cpp`, `imgui_internal.h`, `imgui_tables.cpp`,
  `imgui_widgets.cpp`, `imstb_rectpack.h`, `imstb_textedit.h`,
  `imstb_truetype.h`.
- From its `backends/`: `imgui_impl_opengl3.cpp`, `imgui_impl_opengl3.h`,
  `imgui_impl_opengl3_loader.h`.
- From its `backends/` at the same tag, taken one file at a time from
  `https://raw.githubusercontent.com/ocornut/imgui/v1.93.1/backends/` on
  2026-12-27, when the game moved to SDL3 (FORK-148) and the SDL2 backend's
  two files were removed: `imgui_impl_sdl3.cpp`, 44,853 bytes, sha256
  `306060dffa276b574f0541194e8e079c1685c29c1095602a3972de0bb23171e7`, and
  `imgui_impl_sdl3.h`, 3,901 bytes, sha256
  `fa184f17d59d31e986df2e827ef964d7b3c28bcba7789643a4aaaed344cb868e`. Each
  was checked against the file's Git hash in the tag's tree, as GitHub
  lists it (`05f6498f1d252ab2eabd29990e0e8fa9c301713b` and
  `0720283c0cddae62b99e3bb50b1c91791742582a`).

To update, replace these files from one release and change the version here,
in `tools/THIRD_PARTY_NOTICES.txt` and in `scripts/port/pose_lab.md`. Do not
edit them in place.
