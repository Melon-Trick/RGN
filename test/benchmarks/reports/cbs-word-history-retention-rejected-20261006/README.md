# Groupe CBS encore refusé sur la référence de rétention

PLAN-001 / ARCH-001 / REG-002, **6 octobre 2026**, référence `5d645b64`.
Le prototype historique final est rejoué après la séparation nœud/clé :
comparaison intégrale portable conservée, politique de rétention de main,
cache/quotas/configuration du groupe inchangés. L'objet CBS est substitué
dans une bibliothèque isolée ; main et ses binaires restent inchangés.

**Le groupe reste exclu.** Aller12 : 704 224→668 487 contrôles,
3 173 964→3 151 308 octets,907→855 états ; retour12 exact163 975/
2 794 460/53. Aller24 : un million,371→372 états,
5 317 472→5 318 024 octets, **+552 refusés**. La rétention réduit le
surcoût précédent576 de24 octets ; elle ne le fait pas disparaître.
Aucune compensation par les économies de rétention/cache, aucun seuil relâché.
Arrêt avant retour24, variantes, corpus/Java/publication et timings.

## Quatre catégories

1. **Stockage/historique** :153 620 contrôles indépendants, cinq capacités,
  960 mots empruntés, deux propriétaires wide/packed ; identités complètes,
  canaries, collisions et lifetime. Aucun pool supplémentaire, getters purs,
  histoire uniquement pour choisir des probes encore payées. Clang/GCC exacts.
2. **Bornes/refus** : deux substitutions4 536 valeurs,1 347 192 buts
  indépendants,114 améliorations strictes ;1 974 préfixes budget/cancel,
 144 transitions et48 seuils PMR chacune. Math/travail/appels Clang/GCC exacts ;
 3 240 petits vector<bool> restent4 octets Windows contre8 Linux, valeurs
  brutes conservées. Conversion entière corrigée du prototype reste privée.
3. **Anciens consommateurs/gardes** : les deux12 passent puis24aller échoue
  au garde mémoire. Tous les champs natifs et différences sont retenus ;
  aucun succès24, qualification de timing ou rejet de preuve negative masqué.
4. **Architecture/recettes** : mêmes contrats retained, borrowed/factory et
  kernels exacts ; comparaison de State portable reprise de main sans recopier
  la rétention. Trois unités strictes finales passent. Le snapshot du driver
  reserve sa capacité connue après un refus lint conservé ; sorties identiques
  après correction Clang/GCC, bibliothèque/campagne native inchangées par SHA.
  Cette revue ne certifie pas l'architecture globale ni de gain CPU.

Prochaine piste : certifier une borne de petits sous-graphes pondérés avant
sa composition physique, avec oracle exhaustif, contrats de budget/numérique
et garde-fous historiques. Les heuristiques [WDG IJCAI2019](https://www.ijcai.org/proceedings/2019/0063.pdf)
motivent les contraintes de couplage ; les [adaptations CCBS](https://arxiv.org/abs/2101.09723)
ne remplacent pas les prévisions physiques ni les départs quantifiés de RGN.
Ceci est une piste, sans qualification ni solver global ajouté. Aucun ticket clos.

Sources/commandes/scènes/outputs/receipts dans evidence.zip, CRC/SHA par entrée
vérifiés. Reproduction : producteurs archivés et DEVELOPMENT.md ; avant toute
intégration comportementale, poursuivre NATIVE_REGRESSION.md après les gardes.

![Gardes refusés](refusal.png)
Vert : baisse/égalité ; rouge : hausse. Mêmes configurations et quotas ;
deux12 arrivent,24 reste refusé. Le comparatif précédent576 reste archivé.
