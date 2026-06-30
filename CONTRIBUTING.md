# Contribuire

Postale accetta modifiche piccole, verificabili e coerenti con la roadmap.

Prima di proporre una modifica:

1. compila con un compilatore C++20;
2. esegui `ctest --test-dir build --output-on-failure`;
3. aggiungi test per ogni nuova funzione;
4. non includere asset privi di autore e licenza;
5. non introdurre telemetria, esecuzione di codice nei pack o salvataggio in
   chiaro di credenziali.

Lo stile privilegia moduli semplici, ownership esplicita e fallimenti leggibili.
La GUI non deve contenere logica del motore email.
