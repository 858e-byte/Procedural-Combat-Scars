-- Procedural Combat Scars - ProceduralCombatScars.dll (SKSE)
-- Copyright (C) 2026 nozarashi001
-- Licensed under the GNU General Public License, version 3 or (at your option) any later version.
--
-- Build: build.cmd (portable xmake, caches in the toolchain folder: PAD_TOOLCHAIN, else ../../toolchain; nothing on C:).
set_xmakever("3.0.0")
set_config("skyrim_vr", false)
includes(path.join(os.getenv("PAD_TOOLCHAIN") or path.join(os.scriptdir(), "../../toolchain"), "src/commonlibsse-ng"))

set_project("ProceduralCombatScars")
set_version("0.9.52")
set_languages("c++23")
set_warnings("allextra")
set_encodings("utf-8")
add_rules("mode.release")

target("ProceduralCombatScars")
    add_deps("commonlibsse-ng")
    add_rules("commonlibsse-ng.plugin", {
        name = "ProceduralCombatScars",
        author = "nozarashi001",
        description = "Procedural Combat Scars: the blows taken leave scars on the skin"
    })
    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src", "../extern")
    set_pcxxheader("src/pch.h")
    -- no folder of the PC it was built on in the DLL (the log tells the source file of its lines)
    add_cxflags("/d1trimfile:" .. path.translate(os.scriptdir()) .. "\\", { force = true })
