"""Collects the licence texts of everything Unreal puts inside the packaged game.

Usage: python Tools/make_notices.py [Unreal folder]
Writes "Tools/THIRD-PARTY NOTICES.txt", which zip.sh puts next to the game.
The list comes from the libraries named in Intermediate/Build/Win64/x64/HuntGame/Development/HuntGame.exe.response
and the DLL files in the package. Check it again after a change of Unreal version or plugins.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
UE = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "E:/UE_5.9")
THIRD = UE / "Engine/Source/ThirdParty"
LICENSES = THIRD / "Licenses"

MIT = """Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE."""

BSD3 = """Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

  * Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
  * Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
  * Neither the name of Google, nor the WebM Project, nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE."""

# Name in the notices, then a file in Licenses, or the text itself.
PARTS = [
    ("Roboto (font)", "ROBOTO_License.txt"), ("Noto (font)", "Noto_License.txt"),
    ("AMD GPU Services", "Copyright (c) 2020 Advanced Micro Devices, Inc. All rights reserved.\n\n" + MIT),
    ("BLAKE3", "Blake3_License.txt"), ("Blosc", "Blosc_LICENSE.txt"), ("Boost", "Boost_LICENSE.txt"),
    ("CityHash", "CityHash_License.txt"), ("curl", "Libcurl_License.txt"), ("Direct3D 12 headers", "D3D12-Headers_License.txt"),
    ("Embree", "Embree_License.txt"), ("FreeType", "Freetype2.4.4_License.txt"), ("HarfBuzz", "HarfBuzz_2-4-0_License.txt"),
    ("ICU", "ICU_64-1_License.txt"), ("Imath", "Imath_LICENSE.txt"),
    ("Intel Extensions Framework", "Copyright (C) 2020 Intel Corporation\n\n" + MIT),
    ("Intel ITT API", "ITTAPI_License.txt"),
    ("Intel Metrics Discovery", "Copyright (c) 2018, Intel Corporation\n\n" + MIT),
    ("Intel Threading Building Blocks", "Intel Thread Building Blocks_License.txt"),
    ("KISS FFT", "KISSFFT1.29_License.txt"), ("libjpeg-turbo", "libjpeg-turbo_License.txt"), ("libpng", "libPNG_v1.5.2_License.txt"),
    ("LibTIFF", "LibTiff_License.txt"),
    ("libvpx and libwebm", "Copyright (c) 2010, The WebM Project authors. All rights reserved.\n\n" + BSD3),
    ("libwebsockets", "libwebsockets_notice.txt"), ("LZ4", "LZ4Lib_v1.7.4.2_BSD_License.txt"), ("MikkTSpace", "MikkTSpace_License.txt"),
    ("nghttp2", "nghttp2_License.txt"), ("Ogg and Vorbis", "OggVorbis1.2.0_License.txt"), ("OpenEXR", "OpenEXR_License.txt"),
    ("OpenSSL", "OpenSSL_License.txt"), ("OpenVDB (its source code is at https://github.com/AcademySoftwareFoundation/openvdb)", "OpenVDB_License.txt"),
    ("Opus", "Opus_License.txt"), ("RapidJSON", "rapidjson_License.txt"), ("Recast", "Recastv1.4.2_License.txt"),
    ("xxHash", "xxHash_License.txt"), ("zlib", "Zlib_License.txt"),
]

HEAD = """WILDLY UNFAIR: THIRD-PARTY NOTICES
==================================

Wildly Unfair uses Unreal(R) Engine. Unreal(R) is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal(R) Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.

Steamworks, Copyright Valve Corporation. Steam and the Steam logo are trademarks and/or registered trademarks of Valve Corporation in the U.S. and/or other countries.

This game also contains files from Microsoft (DirectX, XAudio2, PIX event runtime, debugging help library) and NVIDIA (Aftermath, NVAPI), under their own licences.

The software below comes with Unreal Engine. Its authors ask that these texts travel with the game.
"""


def read(name):
    raw = (LICENSES / name).read_bytes()
    try: text = raw.decode("utf-8-sig")
    except UnicodeDecodeError: text = raw.decode("cp1252", "replace")
    return re.sub(r"\n{4,}", "\n\n\n", text.replace("\r\n", "\n").replace("\r", "\n")).strip()


out = [HEAD, "CONTENTS\n" + "\n".join("- " + n for n, _ in PARTS) + "\n"]
for name, where in PARTS:
    text = where if "\n" in where else read(where)
    out.append("=" * 78 + f"\n{name}\n" + "=" * 78 + f"\n\n{text}\n")
path = ROOT / "Tools/THIRD-PARTY NOTICES.txt"
path.write_text("\n".join(out), encoding="utf-8-sig", newline="\r\n")
print(path.name, path.stat().st_size // 1024, "KB,", len(PARTS), "parts")
