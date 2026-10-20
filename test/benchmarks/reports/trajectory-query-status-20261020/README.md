# Provenance des refus de segment — 20 octobre 2026

PLAN-001 / ARCH-001. Le contrat booléen refusait indistinctement une collision,
l'épuisement du travail Volume ou une limite numérique. Une préparation ne peut
pas en déduire qu'elle a le droit d'essayer un autre comportement. Ce lot expose
la provenance de chaque requête ; **il ne livre pas encore le préparateur**.

## Contrat et architecture

Le [contrat public](../../../../docs/trajectory_query_status.md) possède huit
identités C++/C/Java. Le port optionnel `ClassifiedTrajectoryQueries` conserve
la capacité de concurrence indépendante ; aucun nouveau virtuel n'est ajouté
à `TrajectoryConstraint`. Les noyaux Ground et Volume servent les deux ports.
Un ancien `false` reste non classé, un quota ne devient pas collision, et une
exception garde son traitement d'origine. Studio compose les résultats du
terrain et ses propres contrôles sans dernier statut partagé entre requêtes.

ABI 1.133 : nouveau callback optionnel après le préfixe complet de 48 octets,
taille actuelle 56 ; préfixes historiques 40/48 acceptés sans lire la nouvelle
adresse. Extensions tronquées, identités inconnues et callback sans écriture
sont refusés. Le nouvel export ne modifie pas sa sortie lors d'une erreur.
Les entrées fournisseurs/estimations/contraintes du dispatch sont regroupées
derrière un contrat d'assemblage privé ; la table principale garde sa publication.
La garde de 600 lignes reste inchangée.

L'adaptation ajoute O(1) mémoire auxiliaire et un appel d'oracle. RTTI, géométrie,
allocations, callbacks et destruction restent des coûts distincts. La lecture
géométrique Ground garde son scratch O(T) pour T triangles, indépendant de
l’adaptateur ; aucune admission mémoire transversale n’est certifiée.
Le décodage Java retient O(K) références pour K identités et lit en O(1), sans clone de
`values()` par appel. Aucun gain CPU n'est revendiqué. Les réglages, défauts,
seuils et plafonds restent inchangés ; baseline numérique 164.

## Cinq catégories de validation

1. **Noyaux et adaptation natifs.** Ancien refus non classé, permission conservée,
   entrées invalides sans callback, exception originale ; zéro/un avancement
   Volume, 27 combinaisons et neuf requêtes Ground, égalité des permissions.
2. **ABI et propriété.** Huit résultats C, identité invalide, callback muet,
   préfixes réellement alloués 40/48, extensions d'entrée/sortie tronquées,
   sorties préservées et rétentions libérées ; layout et exports contrôlés.
   Memcheck Linux : 22 allocations/libérations, zéro erreur et zéro fuite.
3. **Java FFM et publication.** Ancien oracle, huit résultats, seconde rétention,
   exception originale, résultat nul, invalides sans callback et reprise sans
   erreur résiduelle. Suite complète et publication locale passent sur Windows et Linux.
4. **Composition Studio et anciens consommateurs.** Huit résultats imbriqués,
   refus historique, quota local, annulation, mutation de source et contact.
   Windows et Linux : 35 contrats par plateforme passent, dont Recast,
   mondes édités, modèles pilotés,
   configuration et imports. Deux anciens replays d'escalier conservent tous
   leurs faits d'acteur hors durée de requête : 724/731 pas. Capture native
   `prediction-modes.png` inspectée ; orange = suivi, bleu = freinage, cercles =
   départs, étoiles = fins observées, même scène et mêmes échelles.
5. **Gardes et revue.** 11 tests de parité avec mutations C++/C/Java, huit tests
   du runner de développement, six unités de production Clang-tidy 22 passent
   avec les checks configurés. Le premier build a refusé la taille du dispatch ;
   après extraction, le premier passage a trouvé le manifeste d'exports à
   compléter. Ces refus sont conservés, sans exception ajoutée aux gardes.

Le SDK complet reconstruit rejoue les 100 prévisions conditionnelles : suivi
47/50, freinage explicite50/50. Les huit fichiers sont strictement identiques
aux sorties du lot précédent, y compris travail, états physiques, statuts et
rétentions. Aucun gain CPU ni arrivée collective supplémentaire.

## Reproduction et limites

```sh
python tools/test/development.py --scope trajectory-query-status --build <build-configure> --jobs 4 --publication --output <rapports>
python -m unittest discover -s tools/test -p test_java_api_parity.py
python -m unittest discover -s tools/test -p test_development.py
```

L’archive vérifiée retient commandes, sorties et manifestes. Le
reporteur Studio retourne intentionnellement 3 pour une observation sans
qualification de physique hôte ; son JSON, ses échecs et ses métriques sont
vérifiés directement. Le renderer Windows sans matplotlib est remplacé par
le même outil sous WSL, sans relancer la simulation.
Le commentaire Ground a été corrigé après les compilations : son scratch
existant est O(T), il n'est pas sans allocation. Les deux headers conservés
ont exactement les mêmes tokens hors commentaires, vérifiés dans l'archive.

Ce lot ne requalifie pas les 21 benchmarks, toute l'architecture, le desktop
interactif ou la mémoire transversale. Les trois refus isolés et les neuf grands
refus Ground restent ouverts. Préparation native avec modes autorisés, crédits
cumulatifs, échéance absolue, propriétaire mémoire et publication atomique reste
la prochaine unité ; aucune relance sur budget/annulation/source périmée.
