# Theater Runtime

```text
Soglia: POSTALE-THEATER-RUNTIME-002
Scopo: registrare, valutare e comandare effetti senza esecuzione arbitraria
```

Il runtime è core C++20 e non dipende da Qt. Non contiene ancora implementazioni
visuali.

## Componenti

- `EffectDescriptor`: identità, categoria, durata massima, requisiti e matrice
  delle modalità consentite.
- `EffectRequest`: evento minimale e contesto necessario alla policy.
- `EffectDecision`: verdetto machine-readable, fallback, suono e durata.
- `EffectRegistry`: validazione, unicità e consultazione dei descriptor.
- `TheaterController`: interrogazione di `ExperiencePolicy`, audit e comando
  filtrato alla UI.
- `ScenicEventBus`: consegna thread-safe di eventi minimali senza corpo email,
  allegati, password o token.

## Flusso

```text
ScenicEvent
    ↓
EffectRequest
    ↓
EffectRegistry + ExperiencePolicy
    ↓
EffectDecision
    ├─ DENY_*  → audit tecnico
    └─ ALLOW_* → EffectCommand minimale → UI
```

Un comando UI contiene soltanto identificatore effetto, tipo evento, variante,
suono consentito, durata totale e durata animata. L'account, il conteggio e il
contenuto del messaggio non vengono inoltrati al renderer dell'effetto.

## Registrazione

Il registro rifiuta:

```text
ID non validi o duplicati
nome o durata mancanti
durata superiore a 1200 ms
contenuti remoti richiesti
effetti non ammessi in alcuna modalità
animazioni che ignorano riduzione movimento o batteria
effetti safe mode che richiedono animazione, suono o rete
```

## Decisioni

I verdetti includono `ALLOW`, `ALLOW_REDUCED`, `ALLOW_SILENT` e cause di
negazione specifiche per modalità, accessibilità, batteria, spam, phishing,
rete, durata, effetto o evento sconosciuto.

Spam e phishing bloccano ogni effetto non appartenente alla categoria
`Security`. Un avviso di sicurezza statico può quindi restare visibile senza
riattivare la scenografia del messaggio.

## Audit

L'audit riceve soltanto:

```text
effect_id
event_type
decision_code
```

Non riceve account, mittente, oggetto, corpo, URL, allegati o credenziali.

## Fuori soglia

`POSTALE-EFFECT-NEW-MAIL-ENVELOPE-001` è il primo consumatore visuale del
runtime e resta separato da questa fondazione.
