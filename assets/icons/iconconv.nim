# Qv2ray Icon Converter
# Author: DuckSoft <realducksoft@gmail.com>
# Licensed under The Star And Thank Author License (SATA License) & GPL 3.0.

import os
import strformat
import asyncdispatch
import strutils
import sequtils

const macOSIconSizes = [16, 32, 128, 256, 512, 1024]

proc svg2PngWithSize(sz: int): Future[int] {.async.} =
    let targetFilename = fmt"qv2ray.{sz}.png"
    if os.existsFile(targetFilename):
        echo fmt" => Skipped: {targetFilename}..."
        return 0

    let cmdline = fmt"convert -background none -geometry {sz}x{sz} -density {4*sz} qv2ray.svg {targetFilename}"
    echo fmt" => Converting: {targetFilename}..."
    return os.execShellCmd(cmdline)

proc generateMacOSIcon(): Future[void] {.async.} =
    discard waitFor all(map(macOSIconSizes, svg2PngWithSize))
    var cmdline = "png2icns qv2ray.icns "
    let macOSIconFilenames = map(macOSIconSizes, proc (size: int): string = fmt"qv2ray.{size}.png")
    cmdline &= join(macOSIconFilenames, " ")
    discard os.execShellCmd(cmdline)

proc main() {.async.} =
    echo "Qv2ray Icon Converter"
    waitFor generateMacOSIcon()

waitFor main()
