# Architettura

Postale è organizzato in livelli:

```text
QML UI
  ↓
Application controller
  ↓
Experience Policy
  ↓
Mail engine
  ↓
Storage · Sync · Security
  ↓
Linux platform layer
```

Il core applicativo è C++20 e non dipende dalla UI. La shell Qt/QML usa il core
attraverso controller espliciti; non accede direttamente allo storage o alle
credenziali.

## Confini

- `app`: ciclo di vita e opzioni runtime;
- `accounts`: configurazione degli account, senza segreti persistiti;
- `mail`: IMAP, SMTP e MIME;
- `storage`: database, Maildir, cache e bozze;
- `renderer`: rendering e modalità di lettura;
- `security`: sanitizzazione e policy;
- `theater`: animazioni ed effetti opzionali;
- `packs`: asset installabili senza codice;
- `platform`: XDG, keyring, notifiche e integrazione Linux;
- `ui`: sola presentazione QML.

`--safe-mode` disattiva scenografia, suoni, temi esterni e pack non verificati.
Il motore posta non deve dipendere dal Theater Engine.

La QML riceve capacità risolte da `ExperiencePolicy`, non permessi impliciti.
Riduzione movimento, risparmio energetico e contesto di rischio possono quindi
spegnere una funzione senza duplicare condizioni nei componenti visuali.

Gli effetti passano inoltre da `EffectRegistry` e `TheaterController`. La UI
riceve solo `EffectCommand` approvati; non può lanciare direttamente descriptor
o trasformare eventi email in payload grafici arbitrari.
