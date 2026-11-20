# Objectif RGN

## Tâche courante — Lissage adaptatif et B-spline cubique

L'utilisateur demande une sélection automatique optionnelle par situation,
avec plusieurs objectifs, et délègue le choix des algorithmes. U24 exige des
passes composables, des contraintes physiques et des ressources explicites.

Ajouter l'enum `SmoothingMode` et `.mode()` avec `Optimal` par défaut dans
les builders C++ et Java. Les modes sont optimal, confortable et équilibré.
L'optimal compare le coût exact de chaque raccourci essayé et du suffixe
inchangé jusqu'à la fin de la fenêtre. Le choix se fait à chaque curseur.
Utiliser les fenêtres et jonctions
du propriétaire existant. Une politique choisit une passe par fenêtre.
La sélection équilibrée distingue direction continue et virage. Les crédits,
essais et limites sont partagés. Le confort privilégie la spline naturelle
si elle est configurée, et une B-spline sinon. Un refus physique normal garde
le parcours préparé via le contrat de passe. Les erreurs et épuisements
conservent le statut transactionnel existant. La sélection globale de toutes
les courbes aurait un coût en mémoire, validations et copies supplémentaires.
[OMPL, simplification et contrôle de validité](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) ·
[Nav2, lissage contraint par tronçons](https://docs.nav2.org/jazzy/configuration_and_development/configuration_guide/smoother_plugins/constrained_smoother/configuring_constrained_smoother/) ·
[CHOMP, compromis et contraintes de trajectoire](https://publications.ri.cmu.edu/chomp-covariant-hamiltonian-optimization-for-motion-planning).

Ajouter la B-spline uniforme cubique comme passe autonome. Calculer ses
positions et tangentes intérieures par support local en un balayage. La
réalisation conserve les états externes et passe par les raccords du modèle.
Une B-spline interpolante avec résolution globale apporterait une autre
contrainte et un système supplémentaire. Qualifier la formule intérieure,
les passages protégés, les refus, la composition et les quotas.
[MIT, base et support local](https://web.mit.edu/hyperbook/Patrikalakis-Maekawa-Cho/node17.html) ·
[Université du Michigan, base cubique uniforme](https://web.eecs.umich.edu/~sugih/courses/eecs487/lectures/37-B-splines%2BNURBS.pdf) ·
[Imperial College, évaluations de la base uniforme](https://www.doc.ic.ac.uk/~wbai/notes/BSpline/BSpline.html).

Les 41 CTests natifs et les trois contrats Java passent par plateforme
sur Windows et Linux x64, avec inventaire JNI et régressions régionales.
Les preuves et décisions sont archivées dans docs/kernel.md. Vérifier les
paquets issus des mêmes sources et l'assemblage Maven Local avant clôture.
Les autres algorithmes demandent un lot séparé avec leurs critères propres.
