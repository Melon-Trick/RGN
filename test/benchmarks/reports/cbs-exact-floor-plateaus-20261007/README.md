# CBS exact : observer les bornes déjà payées

PLAN-001 / ARCH-001,7 octobre2026. Instrumentation privée du produit
`74ee6b20`, sans activation dans main. Les six replays conservent **tous leurs
champs hors temps** :deux12 arrivent, les quatre24 essayés restent au million
de contrôles. Les quatre autres grands cas n'ont pas été rejoués ici.

## Quatre catégories

1. **Contrat, ownership et limites.** Port de transitions readonly/noexcept
   existant, valeurs copiées après préparation et héritage de la borne.
   Aucun oracle supplémentaire, crédit de travail, allocation par événement
   ou champ Node ;tailles88/104 contrôlées. Capture de forme partagée avec
   les traces précédentes, état de conflit inconnu explicite et non classé.
   Buffer privé2752512 octets avant les verrous, écriture après libération ;
   allocation hors PMR :aucune qualification CPU/mémoire totale de la trace.
2. **Substitution et optimum indépendant.** Clang22/GCC13 Linux, GCC13
   Windows et ASan/UBSan NDEBUG.768 graphes appariés/1536 recherches et393216
   combinaisons indépendantes par build, trois échelles/exact/facteurs1/1,25/2.
   **768 identités de toutes métriques** entre port absent et recorder,
   options/objectif/travail/admissions/allocations/pic inclus ;feasibilité,
   optimum/borne et libération de toute mémoire vérifiés.
3. **Revue réelle et transfert.** Deux unités natives avec headers privés
   passent le lint strict sous seuil17 inchangé. Refus initiaux conservés :
   qualification du Graph dans la fixture, include direct de l'enum dans
   native, quatre findings de la fixture (liaison interne/includes directs).
   Sources corrigées et quatre builds requalifiés ;native/headless identiques
   après correction d'includes, sources natives inchangées pour la dernière
   réparation de fixture. Six replays transférés par ces identités explicites,
   pas de répétition de Recast/Java/timings inchangés.
4. **Six replays et interprétation.** Oracles physiques, caps originaux,
   configuration consommée et identité hors temps passent. Une fin par trace,
   aucun événement perdu sur six scènes (capacité16384). Les groupes ci-dessous
   mesurent uniquement la partition sélectionnée et ses enfants préparés ;
   les partitions alternatives et les échecs/interruption ne sont pas classés.

![Bornes des enfants](child-floors.png)

Or :borne inchangée ;bleu :borne strictement plus haute que celle du parent.
En bas,gris/or/bleu :zéro/une/deux bornes relevées pour les seuls groupes dont
les deux enfants sont préparés. Axes communs, comptes natifs ;figure inspectée.

| Catalogue | Parents sélectionnés | Enfants préparés | Même borne | Groupes deux enfants :0/1/2 relevés |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 481 | 816 | 443 | 109/166/60 |
| catalog-12-volume-True | 29 | 52 | 37 | 9/13/1 |
| catalog-24-volume-False | 232 | 368 | 145 | 18/92/30 |
| catalog-24-volume-True | 133 | 190 | 54 | 3/37/22 |
| catalog-24-volume-True-order | 140 | 201 | 54 | 3/37/27 |
| catalog-24-volume-True-transform | 150 | 223 | 60 | 4/37/37 |

Un groupe avec zéro ou un enfant observé ne fournit pas un certificat de
cardinalité. Sous quota,la fin du travail n'est pas observée par ce port ;
la dernière préparation partielle n'est pas assimilée à un enfant impossible.
Les nombreux plateaux expliquent une piste de choix, sans prouver qu'une
stratégie sera meilleure ni que les refus exacts sont résolus.

## Suite

Essayer une stratégie privée qui prépare les partitions candidates sous un
contrat propre, sélectionne d'après leurs bornes admissibles et réutilise les
enfants retenus dans l'admission commune. Garder les paiements/annulation,
absence/restart/ownership explicites ;ne pas préparer les enfants deux fois,
agrandir Node ou augmenter les caps. Comparer d'abord la politique historique
sur le moteur partagé puis l'optimum indépendant et les six scènes.
[ICBS](https://www.ijcai.org/Proceedings/15/Papers/110.pdf) et
[f-Aware](https://ojs.aaai.org/index.php/AAAI/article/view/17453) motivent le
choix par effet des contraintes ;ce diagnostic n'implémente ni ne qualifie
leurs algorithmes. RGN doit garder ses certificats continus propres.

Sources/commandes/logs/receipts/replays/traces/analyses et refus dans
evidence.zip ;binaires exclus, identités retenues et copies locales sous build.
CRC/SHA vérifiés Windows/Linux/objets Git committés. Aucun ticket clos,
aucune qualification globale ou preuve de progrès universel.
