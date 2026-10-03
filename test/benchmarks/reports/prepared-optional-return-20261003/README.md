# LINT-002 — retour optional de validation préparée

`invalidPreparedReservations` retourne directement l'optional de validation du
groupe. Il conserve son type, son statut et son résultat sans extraire puis
reconstruire la valeur. Aucun ordre de validation, stratégie, quota ou contrat
public ne change. Le diagnostic strict est conservé avant correction.

## Cinq catégories — Linux x86_64 Clang 22 Release

1. **Analyse stricte : deux unités propres.** Le diagnostic
   `bugprone-optional-value-conversion` du consommateur prioritaire disparaît,
   sans suppression ni changement de configuration. CBS reste propre.
   Source finale identique entre Windows et WSL, une seule ligne fonctionnelle
   modifiée ; conventions RGN/imports Java/IDE/diff vérifiées. Le scan global
   du 11 septembre n'est pas requalifié par ce contrôle local.
2. **Contrats CBS : 10/10**, domaines, oracles d'optimalité, bornes, cache,
   refus/annulation, propriété mémoire et sorties ; build réutilisé.
3. **Consommateurs C++/C/Java : 35/35**, suite Java FFM, Spotless, Javadoc et
   vérification locale de publication dans le même graphe Gradle. Aucun test
   synthétique recopiant la ligne corrigée n'est ajouté.
4. **Studio historique : quatre cas exactement conservés.** Les deux catalogues
   à 12 arrivent **12/12** ; les deux à 24 restent refusés au million de contrôles,
   aucune route publiée et zéro arrivée. Scènes inchangées, codes, compteurs,
   catalogues et audits physiques exactement identiques aux receipts Linux
   précédents. Les autres cartes du lot architectural précédent ne sont pas
   présentées comme une nouvelle campagne du correctif.
5. **Comparatif contrôlé : passed.** 41 métriques exactes sur 26 logs,
   catalogues 2/16/64/128 dans les deux sens, warmup et huit alternances
   référence/candidat/contrôle, politique historique 10 % / 5 ms.
   Processus **1 189,82 → 1 186,74 ms** ; natif avec lancement
   **1 137,76 → 1 136,29 ms**, MAD **29,25 / 29,53 ms**. Les contrôles
   référence bidirectionnels passent ; aucun gain général revendiqué.

La comparaison initiale constate des objets/binaires **différents** après
correction ; `proof.json` conserve ce constat. Les validations sont donc
rejouées. Référence **7a7e4623** : remplacement du seul objet prioritaire
sauvegardé dans une copie de l'archive native, puis lien avec les autres objets
inchangés. Les binaires catalogue et Studio retrouvent **exactement les hashes
complets qualifiés avant correction** ; commandes et objet sont conservés.
Cette reconstruction ne modifie pas les archives ni binaires du build candidat.

Copie WSL sur c738208c avec sources synchronisées ; configuration, sources,
producteurs, logs et rapports retenus. Qualification CPU bornée à ces cas,
aucun nouveau scan global, qualification Windows ARM64 ou GPU. LINT-002,
ARCH-001 et PLAN-001 restent ouverts, avec leurs limites dans le suivi.

![Trajectoires natives des quatre catalogues rejoués](catalog-replay.png)

Image inspectée, échelles communes. Rond : départ, étoile : dernier point.
Vert : arrivé, orange : attente, rouge : échec ; gris : terrain d'origine.
Les refus à 24 ne constituent pas des réussites physiques.

`evidence.zip` : **96 entrées**, **3 948 966 octets**,
SHA-256 `1f5a9b6d456c2b1e18230f50f0ec5a79ca0f6c0e4ea5e71fae8ca71047be6826`.
CRC, tailles, hashes et contenu relus ; seules les catégories décrites sont qualifiées.
