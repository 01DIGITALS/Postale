# Pack System Foundation

```text
Soglia: POSTALE-PACK-SYSTEM-FOUNDATION-003
Formato: .postalepack
Contenitore: ZIP
Schema manifest: 1
Installazione: solo area dati utente
```

Il Pack System tratta ogni archivio come input ostile. Validazione,
installazione e attivazione sono tre passaggi distinti. Nessun asset viene
estratto nella directory definitiva prima del completamento dei controlli.

## Dipendenze

- `libarchive`: lettura ZIP mantenuta e senza comandi shell;
- `nlohmann-json`: parsing rigoroso del manifest;
- OpenSSL EVP: SHA-256 di archivio e asset.

Il core resta indipendente da Qt.

## Manifest

Campi obbligatori:

```text
schema_version
pack_id
name
version
author
license
min_postale_version
max_postale_version
type
description
created_at
declared_size_bytes
permissions
assets
```

Ogni asset dichiara:

```text
path
size_bytes
sha256
media_type
```

Campi sconosciuti sono rifiutati nella versione 1. Questo evita che produttore
e client attribuiscano significati diversi allo stesso manifest.

## Contenuti ammessi

Directory pubbliche:

```text
themes/
stationery/
stickers/
sounds/
postmen/
seals/
stamps/
signatures/
```

Formati iniziali:

```text
JSON
HTML e CSS statici
PNG, JPEG, WebP
OGG, WAV
LICENSE testuale
preview.png
```

SVG, QML, JavaScript, Python, WebAssembly, binari e formati non esplicitamente
ammessi sono rifiutati. HTML, CSS e JSON sono controllati per script, handler
inline, iframe, form, data URI, import e URL remote.

## Limiti

```text
archivio compresso: 64 MiB
contenuto installato: 64 MiB
singolo asset: 16 MiB
manifest: 1 MiB
entry archivio: 512
durata percorsi: 512 byte
```

Sono ammessi soltanto percorsi relativi ASCII portabili. Vengono bloccati:

```text
path traversal
percorsi assoluti
backslash
componenti nascosti
collisioni case-insensitive
symlink e hardlink
device, socket e FIFO
bit eseguibili
file non dichiarati
```

## Pipeline

```text
.postalepack
    ↓
scansione ZIP senza estrazione
    ↓
manifest rigoroso + limiti + whitelist
    ↓
dimensioni + SHA-256 + compatibilità
    ↓
PackInstallPlan con SHA-256 dell’intero archivio
    ↓
riverifica archivio
    ↓
estrazione in directory temporanea 0700
    ↓
riverifica asset
    ↓
rename atomico nello store utente
```

L'archivio viene ricontrollato anche dopo l'estrazione. Una modifica tra
validazione e installazione invalida il piano.

## Store e registry

Percorso produzione:

```text
${XDG_DATA_HOME:-~/.local/share}/postale/packs/<pack_id>/<version>/
```

Lo store rifiuta radici o antenati simbolici. Installazioni esistenti non
vengono sovrascritte. La rimozione accetta soltanto `pack_id` e versioni
semantiche validate.

Il registry ricalcola dimensioni e hash degli asset installati. File alterati,
mancanti, aggiunti, simbolici o eseguibili impediscono l'attivazione. In safe
mode `activePacks()` restituisce sempre un elenco vuoto.

## Preview

`PackPreview` espone esclusivamente nome, versione, descrizione, autore,
licenza e presenza di `preview.png`. Non esegue HTML, QML o codice del pack.

## Modello di fiducia

SHA-256 dimostra coerenza tra manifest, archivio e asset; non dimostra
l'identità dell'autore. Un produttore malevolo può creare hash validi.

La whitelist, i limiti e la scansione statica riducono la superficie d'attacco,
ma non sostituiscono una futura firma crittografica del publisher. Fino a tale
soglia:

```text
pack valido ≠ autore verificato
```

Non esiste download automatico, marketplace o installazione senza conferma.
