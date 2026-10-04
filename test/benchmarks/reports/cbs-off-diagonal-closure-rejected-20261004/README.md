# CBS : fermeture sans diagonales, essai rejeté

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `f5e99dd4`.
Une insertion admise sur un parent fermé sans cycle positif ne modifie pas
ses diagonales : `D(i,f)+gap+D(t,i) ≤ D(t,f)+gap ≤ 0`.
Le prototype sous contrat omet ces cellules sans recopier la fermeture dans
les consommateurs ; les autres cellules gardent l’arithmétique int64, leurs
charges et le PMR. Aucun code expérimental intégré : garde mémoire24 refusé.

## Cinq catégories et décision

1. **Matrices et substitution** : deux politiques, chacune **2 520 cas**,
   capture exacte de la fermeture originale, résultats finaux/refus identiques.
   Plein :474 900 charges ; candidat :464 800,500 réductions strictes.
   Une fermeture réussie paie exactement `n(n−1)` au lieu de `n²`.
2. **Oracle/nombres** : Floyd indépendant retourne la matrice complète sans
   utiliser le statut d’admission. Même faisabilité et chaque valeur finale.
   Trois porteurs dense/diagonales implicites/int16 certifié ; counts1/2/3/8/24/64,
   caps7/32767/32768/INT64_MAX/4, trois parents fermés et sept gaps/deux sens.
   Les matrices et la portée du théorème sont conservées dans les sources.
3. **Contrôles/ownership** : chacune **26 940 préfixes** budget/annulation,
   tous les quotas des petites matrices/cap7 et six quotas des autres scopes.
   Capture originale filtrant seulement les admissions diagonales prouvées :
   préfixes, matrices transitoires et refus exactement identiques au candidat.
   Parent immuable, aucun lease PMR restant ; transient refusé jamais publié.
4. **Studio/gardes** : quatre originaux conservent solutions12, routes/coûts,
   arrivées et sécurité ; travail12 baisse. À24, un état de plus dans chaque
   sens mais **scratch+1 912/+1 904 octets** : **essai rejeté**. Les deux cas
   restent au million et zéro arrivée. Gardes inchangés, aucun seuil relâché.
5. **Architecture/isolation** : contrat de fermeture, stratégie dans son
   fichier, alias central, orchestration propriétaire séparée. Pas de nouveau
   mode/ABI/Java ni branche de scène. Objet CBS substitué seulement dans une
   copie ; sources et production live vérifiées inchangées. Compilation stricte
   Wall/Wextra/Werror/Wconversion réussie ; pas de qualification clang-tidy
   globale du prototype ni nouvelle campagne CPU/broad après son rejet.

| Original | Contrôles | États admis | Delta scratch (octets) |
| --- | ---: | ---: | ---: |
| catalog-12-volume-False | 704224 → 700624 | 907 → 907 | 0 |
| catalog-12-volume-True | 163975 → 163903 | 53 → 53 | 0 |
| catalog-24-volume-False | 1000000 → 1000000 | 371 → 372 | 1912 |
| catalog-24-volume-True | 1000000 → 1000000 | 198 → 199 | 1904 |

La progression supplémentaire augmente ici le stockage retenu. Cette observation
ne permet pas de prédire un gain CPU ni une solution24. La preuve diagonale reste
utile, mais sa réduction de travail n’autorise pas à ignorer le garde mémoire.
Prochaine action : certifier un stockage privé de masques de routes par cardinalité
capturée, avec fallback uint64 complet, ordre/mutations et quotas conservés.
Les anciens scopes du [lot de certification](../cbs-band-certification-20261004/README.md)
restent datés par identité de production ; aucun nouveau pass global revendiqué.
PLAN-001/ARCH-001 restent ouverts. Aucune source retirée ni dossier vide créé.

`evidence.zip` : **51 entrées**, **593630 octets**,
SHA-256 `5f7197a86582cd6f76067ef51be0962f03d09877f105fa2646ee50b7abf8f6a8`. CRC, tailles, hashes et contenu relus.
