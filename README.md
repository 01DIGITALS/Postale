# Postale

> **Già consegnato.**

Postale è un client email scenografico per Linux: motore serio, anima
scenografica. Il progetto combina una base email affidabile con temi, carta da
lettera, notificatori e personalizzazione visiva, senza sacrificare sicurezza
e privacy.

## Stato

Il progetto è in fase iniziale. Sono disponibili:

- core C++20 indipendente dalla GUI;
- shell desktop Qt 6/QML con dati dimostrativi locali;
- modalità sicura e modalità classica;
- percorsi e log conformi alle convenzioni XDG;
- modello account C++/Qt con validazione, schermata locale e persistenza JSON
  atomica;
- Theater Runtime governato con registro, decisioni motivate e bus minimale;
- primo effetto visuale built-in con fallback classico e accessibile;
- validatore e store atomico per pacchetti locali `.postalepack`;
- metadati desktop e AppStream;
- test unitari del core.

La schermata account salva soltanto identità ed endpoint locali: non richiede
credenziali e non effettua connessioni. IMAP, SMTP e il renderer HTML non sono
ancora implementati. L'interfaccia non simula connessioni o invii reali.

## Build

Prerequisiti:

- compilatore C++20;
- CMake 3.21 o successivo;
- Qt 6.4 o successivo con Quick e Quick Controls 2;
- Ninja (facoltativo).

Su Ubuntu 24.04:

```bash
sudo apt install build-essential cmake ninja-build \
  libarchive-dev libssl-dev nlohmann-json3-dev \
  qt6-base-dev qt6-declarative-dev \
  qml6-module-qtqml qml6-module-qtqml-models \
  qml6-module-qtqml-workerscript qml6-module-qtquick \
  qml6-module-qtquick-window qml6-module-qtquick-controls \
  qml6-module-qtquick-layouts qml6-module-qtquick-templates
```

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/postale
```

Se Qt 6 non è disponibile, il core e i test possono essere verificati da soli:

```bash
cmake -S . -B build-core -DPOSTALE_BUILD_APP=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

Modalità disponibili:

```bash
postale --safe-mode
postale --classic-mode
postale --scenic-mode
postale --reduce-motion
postale --power-saver
postale --mute
postale --preview-new-mail
```

`--preview-new-mail` è diagnostico: genera un evento locale attraverso il
Theater Runtime e non simula la ricezione da un server.

Validazione QML:

```bash
cmake --build build --target postale_qmllint
```

## Principi

- Postale è autonomo e non dipende da altri prodotti.
- La posta deve funzionare prima della scenografia.
- La scenografia è sempre opzionale.
- Nessuna telemetria obbligatoria.
- Nessun pacchetto grafico può eseguire codice.
- Password e token non saranno mai salvati in chiaro.

## Licenza

Codice distribuito secondo GPL-3.0-or-later. Consulta [LICENSE](LICENSE).
