# PLAN-001 — campagnes et dégagements, 1er octobre 2026

## Référence avant modification du comportement

`b1986c6d`, Windows ARM64 Release, profil `editor-campaign` : **24/24 scènes**
réussies, politiques de qualité inchangées, 38,39 s pour la boucle complète.
Les scènes comprennent Ground, Volume, obstacles, sauts, chutes, échelles,
escalade et évitement. Ce résultat ne couvre pas les foules diagnostiques 15/27.

Le [résumé compact](catalog-baseline.json) conserve les empreintes des scènes,
du programme, des rapports natifs et de l'archive locale. Les rapports complets
restent dans le ZIP indiqué, sans recopier ses 28 Mo dans Git.

```powershell
python tools/test/development.py --scope editor-campaign
python tools/test/test_development.py
```

Les six contrats Python du sélecteur de développement passent. Aucun ticket clos.
Les prototypes non validés ne sont pas des corrections livrées.

## Détours certifiés et partage du budget

Le mode d’arrêt collectif essaie au plus six directions tangentes quand une
proposition normale rencontre un corps. Chaque direction garde les limites
cinématiques, le support du terrain, une reprise du suivi valide et un freinage
complet certifié contre toutes les trajectoires retenues. Freinage explicite et
modèles non holonomes ne deviennent pas des détours. Le catalogue privé reste
séparé de l’orchestration ; aucun nouveau mode public ou changement ABI.

Les alternatives ne consomment que le budget restant après les propositions
normales de tous les acteurs. La première version intercalait ces deux opérations
et régressait sur deux permutations de la scène à deux destinations : le test
négatif dédié conserve cette preuve, et la version livrée corrige cette famine.

- 36 variantes du solveur réel : trois plans, deux directions, trois échelles,
  deux ordres ; corps balayés indépendants et arrivée à vitesse/accélération nulles.
- 37 quotas de prévision vérifient l’absence de famine des propositions normales.
- Le code précédent échoue sur le corps fixe ; le prototype intercalé échoue sur
  le partage des quotas. Les deux sorties négatives sont conservées ici.
- [Matrice complète](matrix.json) : **18/27**, sécurité balayée **27/27**.
  Ellipse **128/128** dans les trois ordres. Passage **23–25/64**, trou et flux
  opposés **0/64** : ces neuf exécutions gardent leur verdict d’échec.
- Coordination **32 contrats + Java**, Studio intentions **7 contrats**, catalogue
  **24/24**, garde foule existant **6 contrats** passent. Les rapports JSON voisins
  indiquent les sélections exactes ; aucun résultat ciblé ne ferme PLAN-001.
- Clang-tidy : **3/3** unités. Aucun clone exact ni erreur AST dans les fichiers
  modifiés ; deux équivalences normalisées sont de courts adaptateurs préexistants.
  L’audit global conserve ses 213 fichiers non parsés : pas de revendication « zéro
  duplication projet ».

![Neuf scènes, mêmes échelles et traces natives](matrix.png)

Le graphe montre les arrivées et les blocages réels. Les mesures ponctuelles
ne démontrent pas un gain de performance ; les benchmarks historiques sont
comparés séparément. La campagne vérifie la cinématique et les corps balayés,
pas une simulation physique hôte (`physics=not_simulated`).

Benchmarks historiques : **3/3** (`avoidance`, `path-following`, `trajectory`),
huit alternances et contrôle référence contre `209a4af3`, seuils inchangés.
[Mesures exactes](timing.json). Aucun gain annoncé.

Garde automatique étendu : **8/8 contrats CTest**, soit les six scènes établies
dans les trois ordres, les quatre cercles historiques et l’oracle.
[Exécution exacte](expanded-gate.json), 97,65 s compilation comprise.
