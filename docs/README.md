# nRFBox web programmer

GitHub Pages site for flashing nRFBox from the browser.

## Enable Pages

1. Push this `docs/` folder to the `cifertech/nrfbox` repo
2. Repo **Settings → Pages**
3. Source: Deploy from branch → `/docs`
4. Site URL: `https://cifertech.github.io/nrfbox/`

## Local preview

```bat
docs\start-server.bat
```

Open `http://localhost:8080/` in Chrome or Edge.

## Releases

Attach board firmware on each GitHub release. The site reads the latest assets automatically:

- Classic OLED (≤ v2.7.2): `nRFBox-oled-vX.Y.Z-merged.bin`
- C5 TFT (v2.8.0+): `nRFBox-c5-vX.Y.Z-merged.bin`
