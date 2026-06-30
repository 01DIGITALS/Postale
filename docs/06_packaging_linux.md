# Packaging Linux

Ordine previsto:

1. build locale Ubuntu;
2. pacchetto Debian;
3. AppImage;
4. Flatpak;
5. RPM;
6. candidatura ai repository.

L'installazione CMake include binario, desktop entry, metadati AppStream e icona
scalabile. L'ID `org.postale.Postale` è provvisorio e deve essere sostituito
prima della pubblicazione con un identificatore controllato dal progetto.

La directory di build non contiene sorgenti ed è sempre eliminabile.
