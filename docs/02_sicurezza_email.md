# Sicurezza email

## Credenziali

Password e token OAuth devono vivere nel keyring del desktop tramite Secret
Service o un backend equivalente. Configurazioni e log non devono contenerli.

## HTML

La policy iniziale è deny-by-default:

- JavaScript disabilitato;
- iframe, object, embed e form rimossi;
- handler di eventi inline rimossi;
- immagini e font remoti bloccati;
- CSS filtrato;
- apertura dei link delegata al browser dopo un'azione esplicita.

## Allegati

Gli allegati non vengono aperti automaticamente. File eseguibili o
potenzialmente attivi ricevono un avviso esplicito, inclusi `.sh`, `.desktop`,
`.AppImage`, `.run`, `.bin`, `.exe`, `.msi`, `.jar`, `.js` e `.vbs`.

## Messaggi sospetti

Spam o sospetto phishing disattivano scene del messaggio, postini custom,
anteprime ricche e risorse remote. La UI mostra il dominio reale dei link e
richiede conferma prima dell'apertura esterna. La scenografia non deve
normalizzare o abbellire un indicatore di rischio.

## Pacchetti scenografici

I `.postalepack` sono input non fidati. Vengono analizzati senza estrazione,
limitati per numero e dimensione, verificati con SHA-256 e installati
atomicamente solo nello store utente. Symlink, traversal, codice, formati non
ammessi e risorse remote sono rifiutati.

Gli hash garantiscono integrità, non identità dell'autore. La firma dei
publisher è una futura soglia distinta.
