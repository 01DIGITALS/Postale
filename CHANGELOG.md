# Changelog

Tutte le modifiche rilevanti di Postale saranno documentate in questo file.

## [Unreleased]

### Added

- Fondamenta C++20 e build CMake.
- Prima shell Qt 6/QML con tema chiaro e scuro.
- Compatibilità verificata con Qt 6.4.2 su Ubuntu 24.04.
- Diagnostico non installato per le catture visuali X11.
- Modalità sicura, classica e scenografica.
- Log locale conforme ai percorsi XDG.
- Account Model indipendente da Qt con validazione e registro locale.
- Persistenza atomica e versionata in `accounts.json`, senza credenziali.
- Adapter `QAbstractListModel` e schermata per aggiungere o rimuovere account.
- Test Qt del ciclo aggiunta, reload, rimozione e validazione.
- `ExperiencePolicy` centrale per modalità, accessibilità, batteria e rischio.
- Contenuti remoti deny-by-default e soppressione scenografica per spam/phishing.
- Specifica `POSTALE-SCENOGRAPHIC-FEATURES-001` tradotta in criteri verificabili.
- Theater Runtime C++20 con descriptor, richieste e decisioni motivate.
- Registro effetti validato, controller con audit minimale e command gate UI.
- Scenic Event Bus thread-safe senza payload sensibili.
- Test dedicati per modalità, fallback, spam, phishing, durata e duplicati.
- Primo effetto built-in `new_mail_envelope`, senza risorse remote.
- Bridge Qt tra Theater Runtime e comando QML minimale.
- Varianti full, reduced e static per modalità e accessibilità.
- Preview locale e test specifici dell'effetto, inclusa privacy dell'audit.
- Manifest `.postalepack` v1 rigoroso e versionato.
- Validazione ZIP senza estrazione con whitelist, limiti e scansione statica.
- SHA-256 per archivio e asset, con protezione dalla sostituzione TOCTOU.
- Installazione atomica nello store XDG utente e rimozione controllata.
- Registry con riverifica degli asset e disattivazione completa in safe mode.
- PackPreview composto esclusivamente da metadati passivi.
- Desktop entry, icona provvisoria e metadati AppStream.
- Test unitari per opzioni runtime, percorsi e log.
