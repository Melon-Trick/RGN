# Préparation pure du servo Lab — ARCH-001 / KIN-001

Le calcul de force est extrait de l’avance Jolt vers
[velocity_servo.h](../../../../test/lab/include/rgn/test_lab/physics/velocity_servo.h).
Le protocole phase/cause/observation/durée est déclaré dans
[physics/step.h](../../../../test/lab/include/rgn/test_lab/physics/step.h), réexporté
par `physics_world.h`, dont les méthodes et types restent identiques.

```mermaid
flowchart LR
    I[Demande et observation] --> C[Préparation pure de force]
    C --> A[PhysicsWorld : contrôle du résultat]
    A --> E[Jolt : unique avance physique]
    E --> O[Reçu : état, cause et temps réels]
```

La préparation ne certifie ni contacts ni déplacement réel. World garde les
verrous, l’obstacle, l’application de force, l’unique Update et la publication.
Les messages, refus et opérations float gardent leur ordre. Les paramètres
proviennent des mêmes observations/scénarios : aucune compensation de gravité,
capture de pose, stratégie, configuration ou ABI SDK supplémentaire.

Revue SOLID locale : calcul séparé de l’exécution ; contrat de valeur réutilisable ;
rejeu de l’ancienne implémentation sous les consommateurs existants ; accès aux
valeurs sans header de corps ; aucune dépendance Jolt/Engine dans la préparation.
La façade opaque et son propriétaire restent en place. Aucun nouveau modèle
prédictif de contacts, backend ou ensemble du projet n’est qualifié par ce lot.

| Catégorie pure | Cas par OS | Échecs |
| --- | ---: | ---: |
| Points fixes avec damping observé | 162 | 0 |
| Réponse libre reconstruite | 72 | 0 |
| Plafond isotrope exact, permutations/signes | 54 | 0 |
| Masse et accélération conservée | 24 | 0 |
| Préparation absente et refus typés | 8 | 0 |

Les320 cas passent aussi dans un exécutable Windows lié seulement à fondation/
framework, sans produit Native complet, Jolt, PhysicsWorld ou Engine. Pas/masse/
accélération suivent les préconditions du scénario validé ; aucune qualification
de tous les calculs extrêmes n’est déduite de ces fixtures.

Cinq seuls CTests Lab par OS passent : corps/scalaires, capture après Update,
sol plat, consommateur procédural et admission Runner. Sont conservés :18 corps,
576 maintiens,72 refus ;288 variantes/252 échecs tardifs bien observés,576 refus
avant backend ;14 parcours composés avec temps/frames/événements corrects.
Les deux unités et leurs headers possédés passent strict/cognitive sous Linux.
Les premiers diagnostics d’include sont conservés : la façade réexporte le
protocole déplacé et les helpers importent leurs types directement, sans
suppression de règle. Pas de revue Clang Windows annoncée.

Le rejeu de l’ancien objet World passe le contrat de corps actuel et conserve36
CSV Ground avec obstacle exactement identiques sous Windows. Contre la référence,
chaque OS garde36 CSV d’obstacle et12 CSV plats identiques. Données procédurales
identiques ; seuls `initial_query_milliseconds` et `wall_clock_milliseconds`
sont exclus du résumé comparé. Horloge simulée et verdicts restent comparés.
L’archive Native Windows est identique au parent ; aucun code SDK modifié.

Le probe préalable du traitement Jolt des arêtes internes conserve0 aller-retour
sur12 configurations :7 refus/5 plafonds sans option,9 refus/3 plafonds avec.
Cette option ne suffit donc pas à qualifier ces parcours et reste hors production.
Les12 traces de référence du probe correspondent aux captures parentes.
[Jolt : collisions fantômes](https://github.com/jrouwe/JoltPhysics/blob/master/Docs/Architecture.md#ghost-collisions),
[contrat du réglage](https://jrouwe.github.io/JoltPhysics/class_body_creation_settings.html).

Un probe de couture hérité du premier wrapper a aussi été exécuté ; il reste
hors qualification et a été retiré du rejeu final. Pas de campagne Java, Studio
ou benchmark globale, ni de gain CPU ou mémoire de navigation annoncé.

Les contacts actuels ne peuvent pas être déduits du compteur cumulatif de
manifolds. Réponse physique, observations/provenances et composition d’un modèle
pur restent ouvertes. Ne pas muter un Jolt vivant dans `INavigationMotionModel::step`.
Le prochain lot réutilisera cette préparation au lieu de recopier le servo.
Les emprunts bruts Scenario/Terrain et le propriétaire de la Factory Jolt sont
des points de code à qualifier par mutation/lifetime et coexistence de mondes ;
les parcours séquentiels actuels ne les prouvent pas.
Compteur remaining128/222 inchangé.

Rejeu en lecture seule des sources, reçus, anciens objets et captures conservées :

```powershell
python -X utf8 test/benchmarks/reports/lab-servo-preparation-20261029/verify.py --check-source
```

Après archive et vérification,74 002 119 octets logiques Windows ont été retirés
du propriétaire fermé et des trois sorties Lab possédées. Archive conservée :
9 027 404 octets. Aucun scratch Linux `rgn-servo-owner-*` ne subsiste ; builds
configurés et références actives préservés, sans prétendre compacter le VHD WSL.
