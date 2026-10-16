# Propositions d’arrivée publiques sous contrat

16 octobre 2026 — PLAN-001 / ARCH-001. ABI additive **1.127**. Le service
géométrique partagé est maintenant appelable en C++/C/Java, sans allocation
native, copie du tableau ou état retenu. L’adaptateur réservé utilise ce même
point d’entrée. **Le placement réactif Studio n’est pas livré par ce lot** :
les refus des foules à seize restent ouverts.

## 1. Contrat et architecture

`NavigationArrivalParticipants` emprunte un snapshot via un port de lecture
synchrone `noexcept`, avec adaptateur de span. La table immuable sélectionne
`tangentGrid` ; l’implémentation reste seule dans `grid_arrival_layout.cpp`.
Le transport C utilise une vue de records à stride explicite, préfixes
versionnés, alignement et arithmétique vérifiés dans `ffi/framework/transport`.
Java transporte les valeurs dans une arène locale, sans copier l’algorithme.

Chaque appel exige indice, option, nombre d’options et marge. Aucun défaut
numérique, réglage caché ou schema override n’est ajouté ; baseline **164**
conservé. La proposition coûte O(n) lectures et O(1) espace natif. Succès signifie
seulement sous-région contenue : requêtes fines, projection, collisions,
prévisions, contrôleurs et publication restent chez le consommateur.

Strict Clang22 : **huit unités C++ et une C11** passent. Documentation :
185 headers /16 contrats de stratégie. Les packages Java et leurs dépendances
sont déclarés et contrôlés. Complexité cognitive mesurée : sélection3, lecture2,
FFI5, vue de transport3, adaptation Engine3, proposition7, grille24 contre22
avant le port de lecture. Les deux points supplémentaires traitent le refus
explicite d’une observation illisible dans le parcours existant ; aucune
nouvelle stratégie ni nouveau seuil de lint. La fixture C11 conserve un
propriétaire unique des ressources et libère le fichier/tableau sur les refus.

## 2. Formule figée et variations

Le corpus partagé comprend **216 groupes /4968 propositions**, groupes de
4/8/16/64, trois échelles, trois verticales, deux translations et trois options.
Il est généré avec la formule de `050dbe39`, sans appeler la nouvelle grille.
Les refus de sous-régions et options redondantes restent conservés.

L’oracle séparé compare aussi **1656 propositions bit pour bit par compilateur**
contre l’adaptateur d’origine, avec les permutations historiques. GCC13 et
Clang22 passent avec ASan/UBSan sur quatre unités natives modifiées, la fixture
et l’adaptateur de référence ; le reste de la bibliothèque est Release.
Il ne s’agit pas d’une qualification globale sous sanitizers.

## 3. C++ / C11 / Java et compatibilité

Windows : **19/19 CTest**, puis **7/7 bindings** et Gradle `check nativeTest`
avec Javadoc/publication locale. Le passage final après durcissement du lecteur
CSV et revue des fixtures reprend sept gardes ciblées, sans rejouer les routes
inchangées. Les premières erreurs de lien, documentation et dépendance Java
sont conservées dans l’archive avec leurs corrections.

Les trois consommateurs Windows produisent la même empreinte sur les4968
propositions : `13528817913470942934`. C++/C11 Linux partagent
`14628460469690720334`. Les coordonnées figées acceptent quatre unités d’arrondi
pour la différence de libm entre plateformes ; les comparaisons C/C++ d’une
même plateforme restent bit exactes, statuts et tolérances exacts. Cette borne
de fixture ne modifie aucune garde géométrique ou physique de production.

L’ABI ajoute un export et un pointeur en fin de dispatch, offset4440,
taille4448 ; les anciens préfixes restent inchangés. Records d’entrée68octets,
sortie32octets. Négociation Windows, ABI historique1.7, disposition Java et
exports passent ; records étendus, stride invalide, débordement de plage,
version illisible et identité inconnue sont couverts. Linux qualifie le
service C++ et sa frontière C isolée, pas une installation complète du SDK
ni Java/FFM Linux.

## 4. Consommateurs historiques

Linux : les **48 configurations publiques Engine** de capsules passent, avec
les contrôles historiques de la fixture. Les **19 paires Studio réservées**
sont rejouées depuis `7dc535bb` : scènes identiques, tous les champs hors temps
CPU identiques et 38 audits balayés passants. Les consommateurs Windows
réservations/CBS/catalogue/Studio figurent dans les19 CTest.

Cette unité expose une formule conservée et change son port de lecture. Elle
ne requalifie pas toute la navigation ni les grands cas réactifs. Les
21 anciens contrats/comparatifs du [lot précédent](../ground-arrival-layout-kernel-20261016/README.md)
restent des preuves de ce lot daté ; aucune nouvelle campagne de benchmarks
généraux n’est revendiquée après ce changement de frontière.

## 5. Profil et suite

![Profil du consommateur Engine](flamegraph.png)

Largeur : part de CPU échantillonnée ; hauteur : pile d’appels, couleurs sans
sémantique métier. Le [SVG interactif](flamegraph.svg) permet l’inspection.
Release, 48 configurations CSV et contrôles historiques, 499Hz/DWARF64K :
3,798s de périodes CPU, zéro perte/inconnu, sorties exactement identiques
avec/sans instrumentation. Support Ground5,01%, CBS23,96% inclusifs ; aucun
échantillon attribué à la grille dans ce profil court ne signifie coût nul.
Aucun gain CPU ni borne de performance universelle n’est annoncé.

Prochaine action : appliquer explicitement cette proposition avant le routage
réactif Studio, conserver les régions demandées, recontrôler les projections,
réutiliser la préparation des contrôleurs et qualifier les topologies/ordres/
transformations/dynamiques avec les anciennes régressions. L’API géométrique
seule ne constitue ni une affectation physique certifiée, ni une preuve de
progression. PLAN-001 et ARCH-001 restent partiels.

[Résultats structurés](validation.json) · [Identités](source-identity.json) ·
[Archive des recettes/sources/sorties](evidence.zip) ·
[Manifeste d’intégrité](archive-manifest.json).
