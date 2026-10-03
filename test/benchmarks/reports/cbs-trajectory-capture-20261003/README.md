# ARCH-001 / PLAN-001 — capture des indices CBS

`cbs/trajectory_capture.h` possède les conteneurs et bornes spatiales dans une
valeur PMR non copiable. Les points restent empruntés aux catalogues et au
snapshot sous le verrou du scheduler. Identités : agents/routes dans l'ordre,
puis tiers conservés, propriétaires remplacés exclus. Destruction : tiers puis
routes, resource et stockage source survivant à la capture et à ses vues.

L'occupant indexé est un contrat de données distinct de l'implémentation physique
du contrôle d'occupation. La sonde de refus d'allocation des tests est partagée
avec la sortie CBS, sans modifier son comportement. Cache, contrôles, recherche,
diagnostics et publication restent chez leurs propriétaires.
Préparation **62 → 56**, capture **6** ; A11 reste ouvert sur paires/admission.

## Cinq catégories validées — Linux Clang 22 Release

1. **Contrats natifs : 10/10.** Routes fixes/catalogues et deux ordres : points
   empruntés, identités/rayons et ordre conservés, PMR imbriqué, nombre exact
   d'allocations/contrôles, déplacement sans allocation et libération finale.
   Neuf refus ordinaires d'allocation et quinze annulations partielles ne
   conservent aucune mémoire. Les anciens contrats de sortie restent verts.
   Clang-tidy strict propre ; cinq contrôles lexicaux complètent la revue du
   calcul, des allocations et des durées de vie sans preuve universelle.
2. **Corpus externe et optimalité : 17/17.** Recast Dungeon/Undulating,
   routes fixes/catalogues, éditions et deux directions ; domaines finis,
   caches/certificats et catalogues jusqu'à 128 participants conservés.
3. **Consommateurs C++/C/Java : 35/35**, Java FFM/Spotless/Javadoc/publication
   locale. Refus d'allocation ordinaires, contrôle final et publication atomique
   historiques conservés. Identités RGN, imports Java, IDE et diff propres.
4. **Studio : 6/6**, douze scènes / 36 arrivées, huit refus au quota original
   65 536. Volume isolé **124,699 s**, timeout original 240 s. Rapports bruts
   conservés ; les [images des mouvements inchangés](../studio-coordination-maps-20261003/README.md)
   ne qualifient pas les autres blocages de foule ou catalogues à 24.
5. **Comparatif contrôlé : passed**, 41 métriques exactes sur 26 logs, huit
   alternances référence/candidat/contrôle et un warmup. Catalogues physiques
   2/16/64/128 dans les deux sens, politique historique 10 % / 5 ms. Processus
   **1 062,06 → 1 069,62 ms** ; natif avec lancement **1 016,13 → 1 025,10 ms**
   (+0,88 %), MAD **1,64 / 3,86 ms**. Contrôles référence bidirectionnels passent ;
   aucun gain général revendiqué.

Les campagnes étendues précèdent le retrait final de l'include standard devenu
inutilisé. Après reconstruction, objet CBS, binaire catalogue et runner Studio
sont identiques octet par octet ; les dix tests ciblés sont rejoués. Les sources
et receipts finaux sont conservés, sans répéter les cartes inchangées.

Référence **0555718e**, binaire/source conservés avant extraction. Copie WSL
sur c738208c, neuf sources candidates LF hashées ; reconstitution depuis la
référence complète, configuration et producteurs retenus.
Les deux catalogues Volume 24 restent au million de contrôles. A11 et les
[critères CBS](../../../../docs/cbs_scalability.md) restent suivis ; ce lot
ne remplace pas la qualification des anciens lots, rejouée séparément.

`evidence.zip` : **203 entrées**, **2 161 898 octets**,
SHA-256 `203547ce704165e013e719acaad28108934368da5dced8633b3a4ff9ebcc944e`.
Tailles/hashes et contenu relus ; seul le périmètre décrit ci-dessus est qualifié.
