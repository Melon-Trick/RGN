# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16f : régulation relative et distances de cible

### Contexte et exigences

U03/U05/U06 demandent mouvements hôtes, stratégies composables et couverture
réelle du steering utilisateur. Ses intentions MAINTAIN_RANGE (8), MAINTAIN_BAND
(9) et FOLLOW (19) exigent une distance relative ; matching de vitesse seul ne
corrige pas cette distance. Le catalogue de couverture les conserve différées.

Les [traces observées](docs/kernel.md#steering-realization) montrent des boucles
avec PURSUE : préférence de croisière vers un point prédit, pas régulateur de
suivi. Cette limite motive une primitive générique de distance, sans correctif
propre à une scène et sans modifier silencieusement la sémantique de PURSUE.
Les tests de réalisation ne qualifient ni convergence générale ni naturalité.

### Autorité et invariants

- Choix techniques délégués : documenter avant code décision, raisons,
  alternatives, limites et trois sources primaires indépendantes pertinentes.
  Travail seul sur main, commit/push par unité ; pas d'approbation répétée.
- Un kernel et les builders/résolveur/observations/autorité existants. Hôte
  propriétaire de la physique ; aucune action walk/jump/dash/flight native.
  Préférence sans effets, phase préparée avec corps entier, reçus et arrêt réels.
- Configuration commune/profil/requête typée, bornes et unités explicites.
  Aucun gain/rayon/temps/budget caché, renouvellement implicite ou snap de pose.
- Mémoire constante par calcul lorsque possible, aucun historique d'agent dans
  le registre partagé. Un .cpp par calcul réel, kernels communs sans fichiers
  alias pour toutes les recettes. Contrats publics par famille, formatage épinglé.
- Préserver steering utilisateur exactement, Foxglove, licences et FlameGraph.
  Arbres/SDK existants, collectes optées et bornées ; tests du composant modifié
  et de ses régressions directes seulement. Pas de campagne complète par défaut.

### Recherche réalisée et direction à instruire — D46

Trois projets primaires indépendants relus le 5 novembre :

1. S01/[Reynolds](https://www.red3d.com/cwr/steer/gdc99/), seek/pursuit/arrival
   et leader following : décrit le dépassement et retour de seek, et le rôle
   du ralentissement près d'une cible. Ne prouve aucune stabilité sous nos
   commandes physiques échantillonnées ou une capture de cible imprévisible.
2. S100/[ros2_control PID](https://control.ros.org/rolling/doc/api/classcontrol__toolbox_1_1Pid.html)
   et [interfaces du contrôleur](https://control.ros.org/rolling/doc/ros2_controllers/pid_controller/doc/userdoc.html) :
   erreurs mesurées, dérivées/temps explicites, feedforward et saturation.
   Deux pages d'un projet, une seule source ; aucun type ROS ou PID importé.
3. S101/[WPILib, feedforward/feedback](https://docs.wpilib.org/en/stable/docs/software/advanced-controls/controllers/combining-feedforward-feedback.html)
   et [saturation](https://docs.wpilib.org/en/stable/docs/software/advanced-controls/introduction/common-control-issues.html) :
   anticipation et correction séparées, limites des actionneurs et accumulation
   intégrale. Même projet, une source ; exemples de moteurs, pas notre physique.

**Direction retenue pour l'étude**, pas formule/API encore qualifiée : comparer
une vitesse de cible explicite plus correction radiale d'erreur, sans intégrateur,
à une composition arrival/matching et à une correction amortie de vitesse relative.
Une bande doit éviter la correction de distance inutile à l'intérieur ; matching
éventuel et dynamique courante ne doivent pas être confondus avec cette erreur.
Raisons : réutiliser les observations/limites, séparer déplacement commun et écart,
éviter l'état persistant et le windup d'un intégrateur non nécessaire au corpus.

Alternatives et limites à trancher avant code :

- Seek/flee à seuil : léger mais changement abrupt, sans amortissement garanti.
- Moyenne pondérée arrive/matching : disponible mais moyenne ne signifie pas
  addition du feedforward et d'une correction ; écart permanent possible.
- Régulation proportionnelle relative : état constant, mais conditions de pas
  de temps, cible plus rapide, latence et saturation à analyser explicitement.
- PD/ressort ou PID : amortissement/intégration possibles, hypothèses et gains
  supplémentaires ; ne pas créer un framework de contrôle ou historique global.
- Bande, coïncidence et distance nulle : ne pas inventer un axe d'échappement.
  Une préférence ne certifie pas une contrainte dure ou l'absence de collision.

### Travail et critères de fin

**D47 — Contrat retenu avant implémentation.** Après relecture S01/S100/S101,
retenir une correction proportionnelle radiale ajoutée (pas moyennée) à la
vitesse de cible. Sans intégrateur ni historique, sans seconde autorité : état
temporaire constant. PD/PID restent des extensions possibles, pas nécessaires
pour ce premier contrat : PD ajoute un gain d'amortissement (sans historique si
la vitesse relative est observée), PID ajoute aussi un état intégral et ses
conditions sous saturation.
Le domaine linéaire de D46a justifie un refus explicite de pas incompatible,
pas une promesse de stabilité physique universelle.

- Bloc optionnel typé SteeringRangeSettings : minimumDistance, preferredDistance,
  maximumDistance en unités hôtes et responseTime en secondes hôtes ; distances
  finies non négatives ordonnées, responseTime fini strictement positif.
  Section steering remplacée atomiquement par les couches existantes, tous les
  blocs présents validés même masqués. Aucun défaut comportemental nouveau.
- Deux clés réelles : rgn.maintain-range et rgn.maintain-band, un .cpp nommé par
  mode et calcul radial commun privé. RANGE corrige distance - preferredDistance ;
  BAND corrige vers la borne la plus proche hors bande, zéro correction dans
  la bande fermée. Pas de ressort séparé, fichier alias FOLLOW ou framework.
- Point statique sans motion : vitesse nulle par définition du point fixe déjà
  contractualisé. Avec motion : mêmes données datées/repère, extrapolation de
  l'âge une seule fois vers maintenant et vitesse explicitement fournie ; aucune
  anticipation arbitraire ajoutée. FOLLOW compose RANGE avec observation mobile
  obligatoire dans la recette documentée, pas alias global de stratégie.
- Préférence = vitesse cible + direction(cible courante - corps) * erreur/responseTime,
  puis bornes communes de croisière/variation appliquées par le registre existant.
  Correction nulle : seulement vitesse cible. Si distance nulle et correction
  non nulle, statut undefinedDirection ; aucun axe inventé ou faux rayon établi.
  Géométrie/division/somme non représentable : numericRange avant publication.
- SteeringInput reçoit interval, la même durée d'évaluation positive déjà
  fournie au registre, jamais l'âge ou la validité de cible. Validateur du mode :
  bloc requis et interval/2 < responseTime, sinon incompatibleInterval ; ces
  préconditions sont vérifiées même à poids nul. La multiplication par 1/2 est
  l'identité algébrique de D46a, pas un réglage caché ; pas de division overflow.
  Nouveaux statuts connus/propagés ; corps et horloge restent inchangés au refus.
- Cette condition ne qualifie ni monotonie, ni corps non holonome, ni jerk,
  ni saturation/latence/rotation 3D arbitraires. Un mélange d'autres préférences
  peut détruire l'équilibre ; une bande de préférence n'est pas un certificat
  de distance dure. Aucun changement de PURSUE/EVADE, toujours utiles séparément.

Comparaison algébrique : avec erreur nulle et cible mobile, ARRIVE fournit zéro
et MATCH_VELOCITY fournit v_cible. Leur moyenne avec deux poids strictement
positifs donne seulement une fraction de v_cible : elle ne maintient donc pas
cette erreur nulle. Matching seul conserve une séparation initiale sans la
corriger. La somme feedforward/correction retenue reproduit v_cible à erreur
nulle ; bornes ou autres mélanges peuvent à nouveau supprimer cette propriété.

**D47 — Garde numérique corrigée avant clôture.** La première écriture h/2<T
rejette à tort h=3*denorm_min, T=2*denorm_min (arrondi du demi-pas à T).
Régression rouge conservée. Employer h<=T ou h-T<T : équivalent à h<2T pour
valeurs positives, sans doubler T ni diviser h. Dans la zone limite T<h<2T,
la différence est exacte en arithmétique binaire à sous-normaux graduels ; S77/
[Goldberg, théorème 11](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html)
complète les trois sources D47 sur ce seul point numérique. Même coût constant,
aucun gain CPU revendiqué ni élargissement du domaine physique du modèle.

**D46a — Première analyse, avant code runtime.** Pour une cible à vitesse
constante, un seul axe (ou direction radiale fixe), sans saturation ni latence,
noter e = cible - corps - décalage désiré, w = vitesse corps - vitesse cible,
h la durée de phase, k > 0 le gain en 1/seconde. Une préférence terminale
v_cible + k*e, réalisée par accélération constante, donne exactement :

```text
e_suivant = (1 - h*k/2)*e - h*w/2
w_suivant = k*e
a = h*k ; q = h*w
[e_suivant ; q_suivant] = [[1-a/2, -1/2], [a, 0]] * [e ; q]
polynôme propre : lambda² - (1-a/2)*lambda + a/2
```

Déduction RGN, non copiée des sources : stabilité asymptotique de ce modèle
linéaire exactement pour 0 < a < 2 ; racines réelles positives jusqu'à
a = 6 - 4*sqrt(2), puis racines complexes de module sqrt(a/2). À a=2, module 1 ;
au-delà, produit des modules > 1. Cette condition ne garantit pas une erreur
monotone avec toute vitesse initiale, ni stabilité des cas saturés/retardés,
rotation de l'axe radial en 3D ou cible arbitraire. Un test favorable ne peut
pas lever ces exclusions.

Conséquence à instruire : SteeringInput expose actuellement état/cible/époque,
mais pas la durée d'évaluation déjà reçue par le registre. Décider explicitement
comment un calcul ou sa validation connaît h, avant de promettre une condition
sur h*k. Ne pas déduire h de validUntil ou sampledAt : ce sont d'autres durées.
Comparer aussi une correction de vitesse relative et les mélanges existants.
Un oracle indépendant doit vérifier la récurrence contre l'intégrale de vitesse
et conserver des contre-exemples hors du domaine, sans en faire du code produit.

**Preuve initiale bornée.** [Étude D46a](docs/evidence/steering-relative-study.zip),
2 864 octets, SHA-256
`4cd1409dcca76a1b3fe4b080aee1f1b1aac5c8d061d34787ea708f34d85ebdbc` :
pilote et 24 comparaisons récurrence/intégration par huit sous-intervalles,
64 phases par cas, h = 0,125/0,5/1 et h*k de 0,125 à 4. Résidu relatif maximal
8,24e-15 ; instabilités hors du domaine conservées. Contre-exemple de monotonie
même avec racines positives : e=0,1, w=4, h=0,5, k=0,5 donne e_suivant=-0,9125.
Calcul scalaire de développement uniquement ; ni contrat runtime ni qualification
physique/3D/saturation/latence déduits de cette étude.

1. Déduire la récurrence échantillonnée pour l'hôte à accélération constante
   entre vitesses terminales ; caractériser le domaine où l'erreur décroît,
   le rôle du pas/temps de réponse et les limites sous saturation/latence.
   Ne pas déduire une stabilité universelle d'une simulation favorable.
2. Consigner la décision mathématique et le contrat public dans ce fichier
   avant réalisation : paramètres typés, unités, validation même à poids nul,
   observations requises, configurations/capacités et refus numériques.
   Pas de promesse de prise en charge avant implémentation et preuves.
3. Réaliser dans motion/steering et le builder existant ; composer FOLLOW
   seulement si la sémantique et les préconditions sont effectivement couvertes.
   Retirer uniquement ce qui est réellement remplacé ; conserver PURSUE/EVADE
   et leurs limites si leurs usages distincts demeurent pertinents.
4. Déclarer le scope dans tools/test/DEVELOPMENT.md avant exécution. Cinq
   catégories : géométrie/sémantique, dynamique relative/échantillonnage,
   composition/configuration, refus/autorité et ressources. Oracles indépendants,
   perturbations et plusieurs pas ; contre-exemples explicitement conservés.
5. Réalisation native Ground/Volume observée dans l'hôte déclaré, traces comparables
   et figures inspectées ; aucune substitution par une courbe prédite. Mesurer
   erreurs de distance/vitesse et variations, pas seulement distance finale.
   Windows/Linux et instrumentation ciblée ; profils seulement si mesure pertinente.
6. Documenter contexte, décisions, preuves et limites dans docs/, couverture
   par intention et remaining à jour sans surqualification ; commit/push puis
   remplacer entièrement ce bloc par la prochaine tâche. Pas de journal ici.

### Prochaine action

Comparer la correction relative aux alternatives et instruire l'accès explicite
à la durée de phase ; consigner paramètres/refus et limites sous saturation/latence
avant de modifier le runtime. L'objectif entier reste actif : ORCA, coordination, orientation,
autres smoothing, dimensions, longue distance et bindings demeurent au backlog.
Aucun blocage externe identifié.
