# Contrat partagé de préparation des membres du catalogue

Restructuration ARCH-001/PLAN-001 du22octobre2026, qualifiée dans ce périmètre.
**38 contrats par OS**, Java/FFM/publication, **23 contrats Studio Windows**,
trois contrôles finaux par OS et **50 rapports historiques concordants par OS**.
Commandes, sources et résultats : `evidence.zip`, inventoriés et empreintés dans
`qualification.json`. Vérifier avec `python verify.py --current`.

Engine et Studio possédaient deux boucles de traversée des alternatives. Leur
ordre membre par membre et leur quota logique de points sont maintenant portés
par `CatalogRouteProducer` / `prepareCatalogMember`, sous
`native/internal/rgn/motion/control/reservation/catalog/member_preparation.h`.
Les producteurs sont empruntés synchrones et substituables ; les transitions
retenu/ignoré/terminé/refusé portent des faits privés. Un refus reste terminal,
y compris un épuisement de points sur une alternative. Aucun transfert d'autorité
ni recherche CBS n'appartient à ce noyau.

## Propriétaires des cinq rôles

| Rôle | Propriétaire conservé |
| --- | --- |
| Intent | `ReservationReplan` et observations/configurations Engine ; document et acteurs capturés Studio. |
| Candidate | Remplacements et prévisions privés Engine ; acteurs candidats et prévisions privés Studio. Le nouveau port ne possède ni plan ni contrôleur. |
| Certificate | Plans/contraintes, admission physique et comparaison des régions dans leurs adaptateurs ; séparation collective sous le certificat CBS existant. |
| Admission | `publishCbsCatalogChecked`, revalidation Engine et publication collective existantes. |
| ExecutionAuthority | Installation des remplacements Engine ou des acteurs Studio après publication réussie ; aucun événement du préparateur n'autorise l'exécution. |

Les étapes de comparaison des remplacements, adaptation des requêtes, préparation
des alternatives et rétention des prévisions restent dans leurs propriétaires.
Les deux anciennes boucles d'options sont retirées. Les choix de routes, l'ordre
des requêtes, les causes de refus, les allocations/captures et les conditions
de publication restent ceux du comportement publié ABI1.138. Le noyau est O(R)
pour R ordinaux et O(1) mémoire locale, hors coûts du producteur ; aucun gain CPU
ou changement asymptotique n'est revendiqué.

## Cinq catégories de validation

1. **Substitution et architecture.** La même suite contractuelle utilise le
   producteur direct et un adaptateur emprunté. Port statique explicite, aucune
   dépendance du noyau vers Engine/Studio/CBS. Revue Clang22, includes, gardes
   de packages et complexité des unités extraites ; orchestrateurs hérités encore
   à décomposer sous ARCH-001, sans exemption supplémentaire.
2. **Transitions et ressources.** Ordinal conservé malgré les alternatives
   ignorées, terminaison explicite, base obligatoire, quota restant partagé entre
   membres, refus typés terminaux, dépassement et propagation des exceptions.
   Le quota de points n'est pas une preuve d'un grant global de travail.
3. **Parcours Engine et transports.** Croisements Volume et dix configurations
   Ground : parcours initial, détour après édition, déconnexion, annulation et
   refus de points dans les deux directions. Les sorties intégrales des clients
   concordent avec le SDK complet figé1.138 ; C/Java/FFM/publication conservés.
4. **Consommateurs historiques.** Cinquante scènes maintenues de coordination et
   catalogue : Ground/Volume, LPA*/D*Lite/Bellman-Ford, transformations et ordres,
   murs, corps/dynamiques variés, catalogues de douze membres. Comparaison de
   rapports complets avec le rapporteur figé ; seuls les neuf noms de télémétrie
   CPU déjà utilisés par les comparaisons historiques sont exclus. Configuration,
   mémoire, trajectoires, refus, sécurité et arrivées restent comparés.
5. **Compatibilité et produit.** ABI1.138, schéma/défauts et identités inchangés ;
   contrats exacts/bornés, gardes C++/C/Java, bindings et publication locale,
   compilation Studio et frontières des consommateurs selon les scopes retenus.

Le lot fonctionnel de préparation base par base, arrêt optionnel au quota et
reçus ABI1.139 est conservé séparément dans une sauvegarde locale vérifiée contre
`beb98829` ; il ne fait pas partie de cette extraction et ne doit pas être
réappliqué aveuglément après elle. Les premiers essais interrompus et les échecs
de revue provisoires ne sont pas des validations acquises.

Le contexte global de tentative entre opérations, les événements des autres
familles, les grands refus Ground et l'acquittement physique hôte restent ouverts.
Le CBS borné conserve son périmètre accepté ; aucun optimum exact supplémentaire
ni conformité architecturale globale ne sont annoncés. La priorité reste la
restructuration avant toute nouvelle fonctionnalité.
