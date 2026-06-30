# Test visuali

La shell può essere controllata automaticamente fino alla creazione della
finestra:

```bash
timeout 5s env QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
  ./build/postale
```

Il timeout `124` senza output diagnostico indica che la finestra è rimasta
attiva senza errori runtime.

Su X11, per acquisire una finestra già aperta:

```bash
cmake --build build --target postale_capture_window
xwininfo -root -tree | grep "Postale —"
./build/postale_capture_window 0xWINDOW_ID postale.png
```

La cattura va ispezionata per layout a tre colonne, leggibilità, ritagli,
sovrapposizioni e indicazione “Demo locale”. Non è mantenuta come baseline
pixel-perfect perché font, scaling e rendering cambiano tra distribuzioni.
