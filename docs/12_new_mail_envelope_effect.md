# New Mail Envelope

```text
Soglia: POSTALE-EFFECT-NEW-MAIL-ENVELOPE-001
Tipo: primo effetto visuale governato
Evento: ScenicEventType::NewMailReceived
```

Una busta minimale appare nell'angolo alto della colonna messaggi, riceve un
glow leggero e scompare. Non apre finestre, non blocca input e non accede al
contenuto dell'email.

## Descriptor

```text
effect_id: new_mail_envelope
category: Notification
maximum_duration_ms: 1200
requires_animation: true
requires_sound: false
requires_remote_content: false
safe: no
classic: sì, ridotto
scenic: sì
reduced_motion: fallback statico
battery_saver: fallback statico
spam/phishing: bloccato
```

Il descriptor è built-in e passa dallo stesso `EffectRegistry` previsto per
gli effetti futuri. Duplicati, durata assente o eccessiva e requisiti remoti
vengono rifiutati.

## Evento

Il payload interno ammette soltanto:

```text
account_id
folder_type
message_trust_level
unread_count
is_spam
is_phishing_suspected
```

Non esistono campi per corpo, oggetto, mittente, header, HTML, allegati o
credenziali. Account e conteggio non vengono copiati nel comando UI né
nell'audit.

## Comando UI

Il bridge Qt espone alla QML:

```text
effect_id
variant: full | reduced | silent | static
duration_ms
animation_duration_ms
sound_enabled
```

`duration_ms` indica la permanenza massima. `animation_duration_ms` può essere
zero: il fallback resta quindi visibile senza produrre movimento.

| Profilo | Decisione | Variante |
|---|---|---|
| Safe | `DENY_SAFE_MODE` | nessuna |
| Classic | `ALLOW_REDUCED` | reduced, 120 ms animati |
| Scenic | `ALLOW` | full |
| Riduci movimento | `ALLOW_REDUCED` | static |
| Batteria | `ALLOW_REDUCED` | static |
| Spam | `DENY_SPAM` | nessuna |
| Phishing | `DENY_PHISHING` | nessuna |

## QML

`NewMailEnvelopeEffect.qml` usa soltanto primitive Qt Quick e Canvas locale.
Non contiene URL, risorse esterne o asset non licenziati. Espone `play()` e
`stop()`; lo stop interrompe immediatamente animazioni, glow e timer.

I dialoghi applicativi rimangono sopra l'effetto. Il componente non contiene
MouseArea o handler di input.

## Verifica

La shell demo offre un pulsante-busta per generare un evento locale. Per test
automatizzati:

```bash
./build/postale --preview-new-mail
./build/postale --classic-mode --preview-new-mail
./build/postale --safe-mode --preview-new-mail
```

Il preview usa il normale bus, controller e audit; non bypassa la governance.
