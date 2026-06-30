# Pack System

Un file `.postalepack` è un archivio di soli asset:

```text
manifest.json
themes/
stationery/
stickers/
sounds/
postmen/
signatures/
preview.png
LICENSE
```

Il manifest dichiara identificatore, versione, autore, tipo, descrizione,
versione minima di Postale, data, asset, permessi e licenza. Deve dichiarare
esplicitamente se contiene temi, suoni, postini, risorse remote o codice; il
campo relativo al codice eseguibile deve essere sempre falso.

Script, binari, tracker e risorse remote obbligatorie sono vietati.
L'installazione futura dovrà validare schema, percorsi, path traversal,
dimensioni, tipi MIME, hash e licenza prima di estrarre qualunque file.

La fondazione implementata, i limiti e il modello di fiducia sono descritti in
`13_pack_system_foundation.md`.
