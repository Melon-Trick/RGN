# Isolation du rejeu Studio Volume

REG-002 / EDIT-001, **3 octobre 2026**. Production identique au lot
`517e5b60` : les six hashes UTF-8/LF correspondent au
[manifeste CBS](../cbs-conflict-contract-20261003/manifest.json).
Clang 22 Release, WSL Ubuntu, JDK 25 ; même build configuré.

Le rejeu à deux workers chevauchait les formations et les quatre cartes Volume :
Volume dépasse 240 s, le scope reste **5/6**. Le rejeu isolé conserve **6/6**,
Volume 189,92 s. Ces résultats restent dans le
[rapport CBS](../cbs-conflict-contract-20261003/README.md).

Seule la propriété CTest `RUN_SERIAL` de
`rgn.editor-coordination-maps-volume` change. Le runner attend la disponibilité
exclusive des workers pour ce test, puis reprend les autres contrôles en parallèle.
Les commandes des six tests, leurs labels et leurs timeouts sont comparés aux
métadonnées précédentes : aucune différence. Les quatre cartes Volume, huit
variantes Ground et huit refus de capacité restent identiques. Aucun seuil,
quota, algorithme ni configuration consommée ne change.

## Rejeu final

```sh
python tools/test/development.py --scope coordination-maps --build build/Linux/clang-dev --configuration Release --jobs 2 --output /tmp/rgn-studio-volume-isolation-20261003
```

**6/6**, CTest 246,86 s. Volume seul **176,00 s**, puis formations **70,85 s**
avec les autres contrôles : audit de foule 8,54 s, Ground 9,22 s, contrats
1,18 s, capacité 0,99 s. Le log établit l'absence de chevauchement de Volume.
Douze scènes / **36 arrivées**, huit refus de capacité explicites, formation
historique et quatre cas de places occupées passent. Pas de recompilation
native : CMake reconfigure ses métadonnées, Ninja n'a aucun travail.

Cette preuve traite la contention entre tests dans cette configuration. Elle
ne garantit pas un délai sur toutes les machines ni ne clôt REG-002/EDIT-001.
Les grands catalogues Volume, les contacts hôtes et les autres plateformes
restent ouverts. Le refus initial est conservé, sans relances jusqu'au vert.

[Archive](evidence.zip), [manifest SHA-256](manifest.json) : **92 entrées**,
1 675 649 octets, SHA-256
`fe15492e04f7609493e405bebd1e8586a09a644c7beac526cd5b15bc48bdd37b`.
L'archive contient reçus avant/après, XML, commandes/métadonnées CTest,
sorties natives des scènes finales, source CMake, hashes de production et
producteur. Intégrité, contenu et correspondance des sources vérifiés.
