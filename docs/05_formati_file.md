# Formati file

## Dati utente

```text
~/.local/share/postale/
~/.config/postale/
~/.cache/postale/
~/.local/state/postale/logs/
```

Messaggi e allegati saranno archiviati per account. SQLite conterrà indici,
stato di sincronizzazione e metadati; Maildir manterrà i messaggi ispezionabili
e copiabili senza strumenti proprietari.

Il formato `.postalepack` è descritto in `04_pack_system.md`.

## Account

`~/.config/postale/accounts.json` usa uno schema JSON versionato. La versione
iniziale contiene un array `accounts` con identità, endpoint IMAP/SMTP,
sicurezza trasporto, metodo di autenticazione, timestamp e stato.

Password, refresh token, access token e altri segreti non fanno parte del
formato. Il metodo `password` indica soltanto il tipo di autenticazione; il
segreto sarà referenziato e custodito dal keyring.

Il salvataggio usa un file temporaneo e sostituzione atomica. File corrotti,
account non validi e identificatori duplicati vengono rifiutati senza restituire
dati parziali.
