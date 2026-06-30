# Interfaccia

La UI offre due livelli:

- **Classico**: cartelle, messaggi, lettura, composer, ricerca e impostazioni;
- **Scenografico**: temi, suoni, buste, notificatori, sticker e firme grafiche.

La scenografia deve essere disattivabile e rispettare riduzione animazioni,
fullscreen e “Non disturbare”. Il contrasto, la leggibilità e l'uso da tastiera
hanno priorità sugli effetti.

La shell iniziale usa dati dimostrativi locali e marca come non disponibili le
azioni non ancora collegate al motore email.

## Validazione

La shell è verificata con Qt 6.4.2 nelle modalità normale, sicura, classica e
scenografica. `postale_qmllint` deve terminare senza warning. Su X11 il target
opzionale `postale_capture_window` può produrre una cattura PNG per ispezione
manuale senza installare strumenti esterni.

Il primo effetto governato è una busta locale nella colonna messaggi. Il
pulsante con icona busta genera un'anteprima attraverso il Theater Runtime;
non chiama direttamente il componente visuale.
