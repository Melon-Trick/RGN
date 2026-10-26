# Préparation des courbes : spans nuls et continuité

Base `623bb5bb`, sous KIN-001/ARCH-001/REG-002. Des points consécutifs identiques
pouvaient publier une trajectoire contenant un intervalle sans tangente exploitable.
Dans l’audit natif de 360 constructions, **72 courbes exposaient 216 échantillons
manquants** aux trois paramètres contrôlés par span. Après correction : **zéro**,
sur Windows et Linux. Ce constat ne certifie pas tous les cas numériques possibles.

## Cause et propriétaire

`FittingAttempt::fit` copie toujours le Path source entier et soumet le même nombre
de points au callback de lissage. Il retire ensuite les positions consécutives
exactement égales de la **proposition géométrique privée**, avant tangentes,
réparation et certification. Il garde la valeur exacte du dernier point, y compris
son zéro signé. Les visites non consécutives d’un même endroit restent ordonnées.
Aucun epsilon de soudure ni point distinct supprimé.

Le Source Path, ses métadonnées, actions et quotas ne sont pas compactés. Les actions
restent explicitement exclues de ce fitting par la validation commune. Une proposition
entièrement stationnaire refuse maintenant avec `invalidPath` ; elle ne publie pas
une courbe sans mouvement. Le quota compte toujours les points **avant** compaction
et refuse avant callback. La mémoire admise et les crédits déjà dépensés ne sont
pas remboursés.

Intent reste la configuration publique ; Candidate le workspace privé ; Certificate
le kernel de cordes balayées et le stamp existants ; Admission la publication après
revalidation ; ExecutionAuthority reste chez les consommateurs. Pas de nouveau
pipeline, mode, ABI, réglage ou défaut. Le même propriétaire sert les stratégies.
La compaction ajoute O(P) comparaisons pour P propositions et O(1) stockage auxiliaire,
sans allocation ni réduction de capacité ; source/scratch restent O(P). Fitting,
certification, callbacks et restitution gardent leurs coûts propres. Aucun gain
CPU général ni amélioration asymptotique du solveur n’est revendiqué.

Après vérification de l’archive et arrêt confirmé des processus du lot,
`cleanup.json` conserve le retrait de quatre objets/exécutables temporaires :
1 575 954 octets logiques. L’ancien objet reste dans l’archive ; les SDK configurés
et références actives sont conservés. Le scratch mesuré avant retrait atteint
7 712 413 octets, au-delà des 4 Mo estimés ; aucun gain d’allocation VHD déduit.

## Cinq catégories ciblées

1. **Rouge puis vert.** 864 variantes permanentes par OS : douze modes natifs,
   trois positions de doublon (début/intérieur/fin), trois échelles, quatre rotations
   et deux origines. Source exacte et métadonnées conservées ; chaque span publié
   est échantillonné à 0, 0,5 et 1 dans ce périmètre. Les jonctions courbes non
   dégénérées gardent leur direction sous une borne d’arrondi de test, pas une
   nouvelle tolérance métier. La source stationnaire et une proposition custom
   légalement effondrée sont refusées. Les boucles non adjacentes sont conservées.
2. **Contrat des propositions.** Le callback voit son compte d’entrée original et
   ses endpoints exacts ; le quota brut refuse sans callback ni requête de support.
   Les anciens refus et certifications réparées restent dans trajectory-shape.
3. **Consommateurs directs.** Six contrats par OS : trajectory-shape,
   trajectory-position, ground-trajectory, motion-route, movement-controller et
   ground-motion-corpus. Après correction d’imports et ajout des assertions, seul
   trajectory-shape est rejoué. Dungeon, douze paires, édition locale et deux sens
   sont couverts ; les parcours projetés exigés par le contrat sont cinématiques,
   sans preuve de contacts Jolt. Aucun Java/Studio/CBS ou corpus sans rapport rejoué.
4. **Différences et continuité mesurées.** 360 constructions par observateur, avant/
   après sous Linux et après sous Windows. Une référence composée de l’ancien seul
   objet de fitting avant l’archive SDK courante évite une seconde copie de SDK.
   **288 courbes sans doublon / 122 256 champs flottants sont identiques au bit près**.
   Douze champs flottants par échantillon sont contrôlés ; cela n’est pas une preuve
   de tous les champs ou de toutes les entrées. Les tables binaires sont conservées.
5. **Revue, mémoire et coût.** Deux unités Clang 22 propres ; les imports manquants
   initiaux restent archivés. Memcheck de trajectory-shape complet : **49 903
   allocations/libérations, zéro erreur/fuite**, 20 596 910 octets cumulés. Un seul
   benchmark, trajectory : huit triplets contrôlés passent au même seuil +10 %,
   jitter 5 ms inchangé ; médianes processus 86,691 / 83,779 ms, limite 95,360 ms,
   contrôle référence stable. Même objet de workload ; 100 courbes Volume et
   20 plans Ground, compteurs et contrats absolus inchangés. Ce n’est pas un gain
   CPU établi ni une qualification des autres benchmarks.

![Présence et tangentes](qualification.png)

Orange : courbes contenant un span inexploitable ; bleu : résultat corrigé.
À droite, maximum de l’écart entre tangentes unitaires sur les deux formes régulières
non linéaires de la fixture, neuf modes ; maximum environ 1,34×10⁻⁷. Cela vérifie une
direction de tangente (G1 sur spans réguliers), pas l’égalité des dérivées selon tous
les paramétrages, ni C2, ni le jerk physique. Les polylignes gardent des coins
(jusqu’à √2 d’écart dans ces formes) et les demi-tours un écart 2 ; ils ne sont pas
silencieusement qualifiés comme jonctions de direction continue. Les courbures et
leurs sauts figurent dans les lignes natives de l’archive.

## Limites et reproduction

La fixture ouverte n’est pas un certificat de corps Ground, Surface ou de contacts.
Les spans extrêmement courts/non représentables, les courbures singulières, les
jonctions entre providers, actions, perturbations et mesures de jerk restent à
qualifier. La correction traite les doublons exacts, sans transformer ces autres
limites en passages. Le point global de continuité reste ouvert.

`qualification.json` indexe les preuves ; `evidence.zip` conserve recettes, sources
avant/après, ancien objet de fitting, mesures et diagnostics. `verify.py` vérifie
l’archive, les résultats et les tables ; `--check-source` ajoute les empreintes des
deux fichiers modifiés. `render.py` produit la figure depuis les sorties natives.
Les builds configurés sont réutilisés ; les exécutables temporaires sont retirés
après vérification et leur rétention est donnée par cleanup.json.

**remaining : 123/222 validées, 99 ouvertes.** Aucun ticket global clos.
