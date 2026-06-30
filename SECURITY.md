# Sicurezza

Postale è ancora in sviluppo e non deve essere usato per account reali finché
IMAP, SMTP, credenziali e rendering HTML non saranno dichiarati pronti.

Per segnalare una vulnerabilità, non aprire una issue pubblica con dati
sensibili. Contatta privatamente i manutentori tramite il canale indicato nel
repository pubblico quando sarà disponibile.

Vincoli non negoziabili:

- credenziali solo tramite Secret Service o keyring equivalente;
- JavaScript, iframe, form, object ed embed disabilitati nelle email;
- immagini remote bloccate per impostazione predefinita;
- nessuna apertura automatica degli allegati;
- pack scenografici composti soltanto da asset e descrittori;
- log locali senza corpi dei messaggi, password o token.
