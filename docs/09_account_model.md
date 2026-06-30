# Account Model

Il modello account vive nel core C++20 e non dipende da Qt.

## Campi

```text
account_id
display_name
email_address
imap_host
imap_port
imap_security
smtp_host
smtp_port
smtp_security
auth_method
created_at
updated_at
enabled
```

`imap_security` e `smtp_security` accettano `none`, `starttls` o `tls`.
`auth_method` accetta `password` o `oauth2`, ma non contiene il relativo
segreto.

## Responsabilità

- `Account`: struttura dati e validazione;
- `AccountRegistry`: add, update, remove, find e unicità degli ID;
- `AccountJsonStore`: caricamento rigoroso e salvataggio atomico dello schema
  JSON versione 1.
- `AccountListModel`: adapter Qt, ruoli QML, caricamento iniziale e mutazioni
  persistenti.

La schermata QML permette di aggiungere e rimuovere configurazioni locali. Non
mostra campi password e non tenta connessioni di rete. Il ciclo Qt è coperto da
test su aggiunta, reload, rimozione e account non valido.
