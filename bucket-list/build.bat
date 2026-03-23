@echo off
echo Iniciando build do bucket-list...
C:\Users\pedro.oliveira\.platformio\penv\Scripts\pio.exe run
if %ERRORLEVEL% EQU 0 (
    echo.
    echo [SUCESSO] Build concluído! O arquivo .bin está em:
    echo .pio\build\m5stack-cardputer\firmware.bin
) else (
    echo.
    echo [ERRO] Falha no build. Verifique as mensagens acima.
)
pause
