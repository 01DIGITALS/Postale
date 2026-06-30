# Specifica scenografica avanzata

```text
Documento: POSTALE-SCENOGRAPHIC-FEATURES-001
Prodotto: Postale
Principio: più controllo, più bellezza, più sicurezza
```

Postale è un client email vero, non un contenitore di effetti. La scenografia
amplifica il messaggio senza ridurne leggibilità, compatibilità o sicurezza.

Ordine vincolante:

```text
affidabilità → sicurezza → leggibilità → personalità → spettacolo
```

## Pilastri

- **Carta:** template leggibili, contrasto verificato, alternativa testuale e
  nessun asset remoto obbligatorio.
- **Busta:** presentazione locale e saltabile; il messaggio resta sempre
  accessibile nella vista standard.
- **Postino:** notifiche opzionali, livelli privacy, rispetto di fullscreen,
  Do Not Disturb e batteria.
- **Teatro:** animazioni con durata massima, disattivazione globale, profilo
  accessibile e nessun blocco di input o invio.
- **Cartoleria:** raccolta locale di asset ispezionabili, rimovibili e muniti
  di licenza.

## Controllo centrale

La UI non decide autonomamente quali effetti attivare. `ExperiencePolicy` nel
core produce capacità effettive a partire da:

```text
modalità sicura, classica o scenografica
riduzione movimento
risparmio energetico
suoni abilitati
temi e postini esterni abilitati
contesto spam o sospetto phishing
```

Regole iniziali:

| Contesto | Animazioni | Scene messaggio | Temi esterni | Postini custom | HTML ricco |
|---|---:|---:|---:|---:|---:|
| Sicuro | no | no | no | no | no |
| Classico | brevi | no | no | no | sì |
| Scenografico | sì | sì | opzionali | opzionali | sì |
| Riduci movimento | no | statiche | invariati | statici | sì |
| Risparmio energetico | max 120 ms | leggere | opzionali | no | sì |
| Spam/phishing | UI soltanto | no | invariati | no | no |

Il caricamento automatico di contenuti remoti resta disabilitato in ogni
modalità. Le eccezioni future appartengono al sottosistema sicurezza e devono
essere esplicite e revocabili.

## Composer

Le modalità previste sono testo semplice, HTML pulito, scenografico e
professionale. L'HTML finale non contiene script, iframe, tracker o dipendenze
remote obbligatorie. Ogni messaggio scenografico deve avere una versione testo
e un'anteprima compatibile.

Sigilli estetici e firme crittografiche devono avere terminologia e indicatori
visivi distinti. Un sigillo non implica identità verificata.

## Pack System

Un `.postalepack` contiene soltanto manifest e asset. Sono rifiutati codice
eseguibile, path traversal, licenza mancante, URL obbligatori, CSS remoto,
formati non ammessi, dimensioni eccessive e hash incoerenti. L'installazione è
sempre locale e preceduta da riepilogo e conferma.

## Accessibilità e prestazioni

- navigazione completa da tastiera e focus evidente;
- contrasto alto, font regolabili e alternative testuali;
- riduzione movimento applicata centralmente;
- lazy loading degli asset e cache cancellabile;
- nessuna animazione per-elemento sulle liste grandi;
- sync e rendering non bloccano il thread UI;
- la modalità classica deve restare un prodotto completo.

## MVP scenografico

```text
tema Classico e Scuro
carta da lettera base
firma grafica semplice
busta locale saltabile
postino minimale
suono opzionale
contenuti remoti bloccati
safe mode completa
cartoleria locale
parser postalepack validato
```

Sono esclusi dall'MVP marketplace online, AI generativa, cloud obbligatorio,
pack scaricabili automaticamente, plugin eseguibili e animazioni nel payload
delle email.

## Definition of Done

Una feature scenografica entra soltanto se è:

```text
opzionale e disattivabile
testata e documentata
accessibile e leggera
compatibile con safe mode e modalità classica
priva di caricamenti remoti automatici
priva di dati sensibili nei log
dotata di fallback testuale
composta da asset con licenza tracciabile
```

La domanda finale non è “quanto effetto produce?”, ma “quanto controllo lascia
all'utente senza chiedergli fiducia cieca?”.
