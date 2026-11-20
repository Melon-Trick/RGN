# Objectif RGN

## Tâche courante — Conditions et branchements du DSL de mission

U25 et U33. L'utilisateur veut une machine d'états générique définie
en C++ et utilisable depuis le builder Robot, avec la même façade Java.
La première tranche porte sur les expressions logiques et la sélection
d'une décision. La machine de mission, le raccord RGN, les actions
interruptibles et les bindings sont suivis dans le [backlog](remaining.md).
La [qualification U30](docs/build.md#native-platform-matrix) y reste ouverte.

### Contrat de la tranche

- Définir les expressions indépendamment du domaine. Une feuille désigne
  une condition fournie par le consommateur, lue dans un snapshot cohérent.
  Le graphe de conditions est immuable après validation. Les lectures
  et le budget appartiennent à l'instance qui évalue la décision.
- Utiliser « vrai », « faux » et « indéterminé ». Une observation manquante
  ou périmée peut produire le troisième résultat. Une limite de travail,
  un échec d'allocation ou un refus d'accès a son diagnostic propre.
- `all` s'arrête sur un faux et `any` sur un vrai. Si la décision dépend
  encore d'une valeur indéterminée, le résultat reste indéterminé.
  `negate` conserve l'indéterminé. `exclusiveOr` demande deux valeurs
  connues. `exactlyOne` est faux dès que deux opérandes sont vrais et
  traite ensuite les valeurs indéterminées selon leur effet possible.
- `ifThen`, `elseIf` et `otherwise` décrivent une sélection ordonnée.
  La première condition vraie choisit sa branche. Si le parcours rencontre
  d'abord une condition indéterminée, il choisit `onUnknown` s'il est
  configuré ou rend un résultat en attente. La branche par défaut est
  choisie après des conditions toutes fausses. La sélection produit une
  référence de branche pour l'appelant.
- Utiliser les quotas de travail et de mémoire existants. Débiter le
  travail de validation et les lectures effectivement nécessaires.
  Après un refus, la sélection rend un résultat explicite sans publier
  une autre branche. Le déterminisme porte sur l'ordre des lectures et
  des résultats à snapshot et budget identiques.

### Choix et limites

La logique binaire avec conversion des données absentes en faux serait
simple à exposer, mais autoriserait une négation à partir d'une donnée
inconnue. La logique à trois valeurs rend ce cas observable. La sélection
conserve l'ordre du DSL natif. Le coût des prédicats personnalisés doit
être débité dans leur propre lecture sous le même crédit.
[PostgreSQL, logique à trois valeurs](https://www.postgresql.org/docs/current/functions-logical.html) ·
[Spécification Java, XOR et court-circuit](https://docs.oracle.com/javase/specs/jls/se25/html/jls-15.html#jls-15.22.2) ·
[W3C SCXML, première branche vraie](https://www.w3.org/TR/scxml/#if) ·
[Projet de norme C++, noms d'opérateurs](https://eel.is/c%2B%2Bdraft/lex.digraph).

Le steering possède déjà une forêt plate, des bornes de sous-arbre
et un parcours sans pile pour ses opérateurs binaires. Examiner le
partage de la validation structurelle et des primitives communes.
XOR et une valeur indéterminée peuvent exiger de retenir le résultat
du premier opérande. Comparer un état temporaire borné au parcours
spécialisé existant. Garder les refus et les coûts du steering comme
contrats de régression. Le découpage vise un graphe construit une fois
et lu par plusieurs instances, avec des prédicats distincts par domaine.
[Gardes natives](modules/rgn-kernel/include/rgn/motion/steering_guard.h) ·
[Harel, composition des décisions](https://www.weizmann.ac.il/math/harel/sites/math.harel/files/users/user50/Statecharts.pdf) ·
[BehaviorTree.CPP, composition et entrées typées](https://www.behaviortree.dev/docs/tutorial-basics/tutorial_02_basic_ports/) ·
[W3C SCXML, évaluation déterministe](https://www.w3.org/TR/scxml/#AlgorithmforSCXMLInterpretation).

### Qualification et prochaine action

Les dix contrats de référence passent en Release sous Windows x64.
Ils couvrent le builder de gardes, la sélection, les distances, les
refus et les ressources. [Périmètre de test](tools/test/DEVELOPMENT.md).

Définir la représentation native des feuilles, nœuds et branches
avec O(1) travail par nœud visité, hors lecture hôte. Décider l'empreinte
de scratch à partir du maximum de profondeur et la documenter.

Exercer cinq catégories ciblées. Tables de vérité avec données manquantes,
court-circuit et ordre des lectures, branches et cas indéterminé, graphe
malformé, puis limites de travail et de mémoire. Rejouer les gardes de
steering touchées. Conserver les résultats dans docs avant de passer
au graphe d'états et aux événements. Le résultat final du projet sera
une même mission C++ et Java qui interrompt un déplacement, attend le
reçu RGN d'arrêt et reprend vers le nouveau but.
