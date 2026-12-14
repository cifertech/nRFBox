@echo off
cd /d "%~dp0"
echo.
echo  nRFBox web programmer (local server)
echo  Open: http://localhost:8080/
echo  (Chrome/Edge required for Web Serial)
echo.
where py >nul 2>&1 && (
  py -m http.server 8080
  goto :eof
)
where python >nul 2>&1 && (
  python -m http.server 8080
  goto :eof
)
echo Python not found. Install Python or run:
echo   npx --yes serve -l 8080
pause
