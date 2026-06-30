# Roadmap

## 0 — Fondamenta

Repository, documentazione, CMake, core C++, shell Qt, icona e metadati Linux.

## 1 — Scheletro app

Finestra principale, layout, tema chiaro/scuro, log locale e modalità sicura.
Build Qt 6.4, lint QML, avvio X11/offscreen e installazione in staging sono
validati.

## 2–5 — Motore email

Il modello account locale, l'adapter QML, la schermata account e il formato
`accounts.json` sono avviati. Restano keyring, test connessione, IMAP, lettura,
SMTP, composer, allegati e sanitizzazione HTML. Queste fasi precedono le
funzioni scenografiche installabili.

## 6–7 — Identità scenografica

Tema base, busta animata, notificatore, carta da lettera e Pack System.
Prima degli asset viene consolidata `ExperiencePolicy`: modalità, riduzione
movimento, risparmio energetico e soppressione per messaggi sospetti.
Il runtime governato di descriptor, decisioni, registro, controller e bus
precede il primo effetto visuale.

La fondazione Pack System è attiva: manifest v1, validazione ZIP, piano
d'installazione, store atomico, registry e preview passiva. Cartoleria e pack
grafici reali restano fasi successive.

## 8–10 — Distribuzione

DEB, RPM, AppImage, Flatpak, beta pubblica e preparazione ai repository.
