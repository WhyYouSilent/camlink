# CamLink AirPlay source - 0.15.10

[Download exact corresponding source](CamLink-AirPlay-UxPlay-1.73.7-7ED6AEE6-Corresponding-Source.zip)

Archive bytes: 733559  
SHA-256: F003A36DAF4B5BA95FD393F8D58A3A79B91F92BE542A544F8C7B936AA8F78C13  
Every-file source manifest SHA-256: F44DB06D1F6240601754EB79F14F4E3EF668553EFDCB28BFB75AD99114F7829C  
Receiver SHA-256: 7ED6AEE6C15A323D2E15BB8C948BB429EFC89F7DC3EF292CB44490CD9AB5FB55  
ZIP readback verified: 127 exact files.

# CamLink AirPlay receiver 0.15.10 — build and corresponding source

The separate CamLink AirPlay screen-view receiver is derived from [UxPlay 1.73.7](https://github.com/FDH2/UxPlay/releases/tag/v1.73.7), exact upstream commit df67c212a433cf6dda3676dd40c097900d24e645, GPLv3. Source and copyright/license notices are preserved. No private signing keys, application credentials, configuration or personal information are present. This receiver is built for ordinary user-consented screen view only, no remote input or audio. A valid signed CamLink parent and separate feature receipt are required before local IPC/network activation.

The exact public receiver built from these sources is 1,122,999 bytes, SHA-256 7ED6AEE6C15A323D2E15BB8C948BB429EFC89F7DC3EF292CB44490CD9AB5FB55. Full native compile 51/51; pure CLV2 frame/subnet/receipt tests passed, including every combination of active non-loopback IPv4 forwarding and weak-host flags. The public native receiver independently refuses active forwarding, weak-host receive or weak-host send; there is no private compatibility mode. Real phone, firewall/selected-network behavior and release installation not covered by these tests. The archive includes every tracked upstream source file, the CamLink additions and changed sources, exact tracked patch, source hashes and build recipe.

## Build instructions

Toolchain: official MSYS2 UCRT64 GCC 16.2.0-9, CMake 4.5.2-1, Ninja 1.13.2-1, pkgconf 1~3.0.12-1, libplist 2.9.1-1, OpenSSL 4.1.1-3, winpthreads 14.0.0.r861.g1ab7bf398-1. GStreamer/Base 1.28.10-1 are only upstream configuration/build prerequisites; the dedicated receiver does not link or redistribute GStreamer. Build with the installed UCRT64 tools; set PATH for this process only.

~~~powershell
$env:PATH = 'C:\msys64\ucrt64\bin;' + $env:PATH
$env:PKG_CONFIG_PATH = 'C:/msys64/ucrt64/lib/pkgconfig'
& C:\msys64\ucrt64\bin\cmake.exe -S . -B build-camlink-locked -G Ninja '-DCMAKE_BUILD_TYPE=Release' '-DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe' '-DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe' '-DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/ninja.exe' '-DNO_MARCH_NATIVE=ON' '-DOPENSSL_ROOT_DIR=C:/msys64/ucrt64' '-DCAMLINK_RELEASE_PARENT=ON' '-DCAMLINK_OWNER_SHA256='
& C:\msys64\ucrt64\bin\ninja.exe -C build-camlink-locked -j1 camlink-receiver camlink-wire-tests camlink-receipt-tests camlink-subnet-tests
& .\build-camlink-locked\camlink-subnet-tests.exe
& .\build-camlink-locked\camlink-wire-tests.exe
& .\build-camlink-locked\camlink-receipt-tests.exe
~~~

This recipe reproduces the source build; byte-for-byte reproduction across directories/environments has not been independently demonstrated. Do not execute the receiver as a standalone service. The actual release requires the signed CamLink parent, exact embedded signed CLV2 asset manifest and detached owner receipt. Normal user-mode application controls remain unchanged. No signing material is provided or required to build the receiver source.

## Bundled dependency corresponding source

Exact retained source archive bytes and SHA-256 verified. The same four official external archive URLs answered HTTP 200 on the prior verified A055 source publication; the unchanged dependency closure is retained. Local copies retained; the small MSYS2 libplist recipe and patch are included in this archive. The MSYS2 GCC and OpenSSL source archives include upstream sources and package patches/recipes. Winpthreads source archive includes the exact git source commit and recipe. Independent nested PGP signature verification was not performed; hashes below refer to the retained bytes.

| Exact file | Bytes | SHA-256 | Source |
|---|---:|---|---|
| libplist-2.9.1.tar.bz2 | 548348 | 6CE6F44BCF2127399C3613ECDB79691F3EC71692CE8E8938F1BEE9420B8BD355 | https://github.com/libimobiledevice/libplist/releases/download/2.9.1/libplist-2.9.1.tar.bz2 |
| libplist-2.9.1-1-PKGBUILD.txt | 2027 | F5C04AEA8CDBA35C3BFF1BD6D79C9AAFE126176517714D8E5D17DBDB9726EE3E | Included in this source ZIP: dependency-recipes/libplist-2.9.1-1-PKGBUILD.txt |
| libplist-2.9.1-1-003-fix-py-soext.patch | 1026 | C9190D4697BC3D97FA20B66A54F2B9F8FE2527560376E2DAE8D168E79CBD272C | Included in this source ZIP: dependency-recipes/libplist-2.9.1-1-003-fix-py-soext.patch |
| mingw-w64-gcc-16.2.0-9.src.tar.zst | 107251427 | 6792C1AC9CE1ECED76344571F495713F02BEB0DF87A8EED50E779FDCFD4F211F | https://mirror.msys2.org/mingw/sources/mingw-w64-gcc-16.2.0-9.src.tar.zst |
| mingw-w64-openssl-4.1.1-3.src.tar.zst | 55874851 | CDBBFA5700321B894940E6C1C6F7D4012FA872F180B8B12CF18BBEAEC595D366 | https://mirror.msys2.org/mingw/sources/mingw-w64-openssl-4.1.1-3.src.tar.zst |
| mingw-w64-winpthreads-14.0.0.r861.g1ab7bf398-1.src.tar.zst | 64674734 | FC029C038B461BBE4D1E4A024BA448A47F01976AB64E116A2BD7DA1CFA09F95C | https://mirror.msys2.org/mingw/sources/mingw-w64-winpthreads-14.0.0.r861.g1ab7bf398-1.src.tar.zst |
Upstream license terms: UxPlay GPLv3, Playfair GPLv3, llhttp MIT. Bundled official UCRT64 runtime packages: libplist GPL/LGPL component terms, libcnary LGPL; GCC libgcc/libstdc++ GPLv3 with GCC Runtime Library Exception; OpenSSL Apache 2.0; winpthreads MIT/BSD 3-clause. Upstream source/author notices and package licenses accompany the distribution; the MSYS2 source templates include exact recipes and patches. Microsoft Windows Media Foundation H.264 decoder is an inbox system component; the separate CamLink adapter uses Windows APIs and does not link the GPL receiver. No claim is made that separate-process design alone determines combined-work licensing.

Exact upstream tracked patch SHA-256 8DD744E27A8F90CA931DC002DCB9D7DA79181A10AE9048FBB6539451B10D5162. CamLink derivative source pin manifest SHA-256 13AC4C7200D58613D63816188FDB17B334F740519FCE2BC03F3A9E12443913A2. Every file's digest is recorded in SOURCE-FILES.sha256 in the archive.