@echo off
setlocal
for %%d in (
    exp01-line-encoding
    exp03-hamming-code
    exp04-crc
    exp05-one-bit-arq
    exp06-go-back-n-arq
    exp07-selective-repeat-arq
    exp10-tcp-say-hello-and-file-transfer
    exp11-tcp-calculations
    exp12-tcp-audio-video-transfer
    exp13-udp-file-transfer
    exp17-pcap-packet-analyzer
    exp18-tcp-multithreaded-chat
    exp19-udp-multithreaded-chat
) do (
    echo === Building %%d ===
    pushd "%%d"
    call build.bat
    if errorlevel 1 (
        echo FAILED building %%d
        popd
        exit /b 1
    )
    popd
)
echo.
echo All experiments built successfully!
