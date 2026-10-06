# Historique PMR de minima hérités CBS — refus conservé

PLAN-001 / ARCH-001, 6 octobre 2026, référence `35cd5573`.

**Cette variante reste privée et refusée.** Elle renforce certaines priorités,
mais le cas Studio12 aller perd sa réussite au quota original. Le retour
augmente aussi travail et mémoire. Aucun plafond, seuil, fixture ou code de
production n'est modifié pour l'accepter.

## Cinq catégories bornées

1. **Ownership et publication.** Historique query-local non copiable/non mobile,
   capacités0/1/2/16, copies possédées dans la même durée de vie PMR. Propriétaire
   et génération de racine refusent les transferts étrangers/redémarrés. Les
   records partiels, normalisés, interrompus et sans preuve sont exclus.
   Le FIFO renouvelle les identités complètes par le convertisseur partagé.
   Les observations courantes sont détachées de la publication précédente ;
   la fusion publie seulement après préparation complète, en phase nonthrowing.
2. **Travail et mémoire admis.** Dix-neuf préfixes de transaction, sept seuils
   PMR, deux annulations avant allocation et deux refus owner/root passent.
   Chaque lecture physique de publication/pending appelle l'admission avant
   l'accès ; la fusion ne manipule ensuite que des copies. Une interruption ne
   remplace pas la publication précédente et le scratch est libéré. Une entrée
   mesure72 octets : à16, les deux buffers propriétaires occupent2 304 octets,
   la copie temporaire peut en ajouter1 152, avant unary/matrice/workspace.
   Le compteur diagnostic `allocations` vise seulement les redimensionnements
   des buffers propriétaires ; il ne compte pas les copies/allocations totales.
   Clang22, GCC13 et ASan/UBSan donnent la même sortie, assertions NDEBUG actives.
3. **Contrats et architecture.** Historique, notification, transaction, plancher,
   composition et rapport sont séparés. Cinq adaptateurs payés sont repris
   byte-identiques ; le commentaire du contrat précise le propriétaire PMR.
   Le plancher hérité utilise le noyau unaire/affectation/cycles intégré ; il
   n'obtient jamais une provenance de minimum canonique du cache. Seuls les
   minima complets à ticks zéro, mêmes acteurs et masques inclus, sur l'oracle
   scalaire original du même preview immuable sont consommés. Aucune propriété
   générique de monotonicité des ticks relevés n'est supposée. La composition
   refuse la capacité objective absente en gardant le domaine historique.
   Strict2 passe : publication7, plancher15, préparation6, composition2,
   contrôleur11 et fixture8, seuil17 conservé. Les refus initiaux d'imports et
   contrôleur18 sont retenus. Le dernier nettoyage d'imports produit un objet
   byte-identique : les replays finaux et consommateurs restent ceux du même
   binaire, sans nouvelle campagne comportementale après ce nettoyage.
4. **Anciens lots et Recast.** Les21 contrats de l'union CBS11/Recast18 passent
   avec12 consommateurs reliés à la bibliothèque privée, sur les objets réels
   et commandes/propriétés Release existants. Corpus externe Dungeon/Undulating,
   routes fixes, catalogues2/4/8/16, deux sens, optimalité, Engine et Studio CBS
   sont conservés. Seuls les chemins des exécutables/CSV de sortie changent.
   La première découverte sans restauration des liens `/tmp` WSL était vide
   et a refusé l'exécution ; le producteur final restaure les liens et vérifie
   le HEAD metadata2c63cb3b avant la vraie sélection21, jamais une suite vide.
5. **Grandes scènes et décision.** Deux campagnes de cinq scènes donnent les
   mêmes champs non temporels après la réparation architecturale. Sur1 308
   préparations,1 295 publient ;206 renforcent réellement la priorité incluant
   le parent. 12 166 observations copiées,20 531 lectures publiées et10 773
   lectures pending sont comptées. Ce ne sont pas des lectures gratuites.

| Scène | Verdict du candidat privé | Écart de contrôles | Écart de pic PMR |
| --- | --- | ---: | ---: |
| 12 aller | 0/12 arrivées, quota1 000 000 ; référence12/12 | +309 250 | −58 288 |
| 12 retour | Arrivées et routes conservées | +19 054 | +3 752 |
| 24 aller | Quota conservé, aucune arrivée supplémentaire | 0 | −105 272 |
| 24 retour | Quota conservé, aucune arrivée supplémentaire | 0 | −34 192 |
| 24 aller transformé | Quota conservé, aucune arrivée supplémentaire | 0 | −92 288 |

La baisse de mémoire des scénarios refusés accompagne moins d'états admis ;
elle ne certifie aucune amélioration de complétion. Le petit corpus passant
ne compense pas la régression Studio12. Aucun timing favorable ni qualification
totale mémoire/CPU n'est annoncé. Les binaires et1 494 entrées natives de
production sont vérifiés intacts ; Studio Windows et C/Java restent ceux du
lot intégré `35cd5573`, sans nouvelle API ou copie d'algorithme Java.

## Suite

Le code privé lance encore l'affectation pour chaque graphe historique positif,
même quand son apport pourrait être dominé par la priorité existante. D'abord
établir un filtre sous contrat, à partir d'une couverture entière réalisable,
pour éviter ces affectations sans manquer un gain possible. Puis examiner
une lecture payée des minima déjà présents dans le stockage canonique afin
d'éviter les deux nouveaux buffers persistants. Ces pistes restent à prouver
et mesurer ; ne pas augmenter les budgets pour conserver cette variante.
Les huit refus Studio24 et les autres obligations PLAN-001/ARCH-001 restent ouverts.

Les sources privées, commandes, CSV, logs, premiers refus et producteurs sont
dans `evidence.zip` ;196 entrées et chaque SHA-256/CRC sont vérifiés. Les
exécutables locaux sont décrits par leurs hashes, sans être publiés dans l'archive.

![Écarts mesurés du prototype refusé](resources.png)

Vert : baisse/égalité du compteur ; rouge : hausse. Le verdict reste refusé,
y compris lorsque le scratch diminue sur une recherche arrêtée au quota.
