# CBS : opportunité cyclique sans triangle sous contrats

PLAN-001 / ARCH-001, 6 octobre 2026, référence `70266d46`.
La composition centrale garde l'opportunité historique primaire et ajoute une
composante cyclique sans triangle sur les identités complètes positives actuelles.
Le collecteur copie un graphe immutable sur pile0..64 depuis les mots partagés et
recontrôle chaque identité actuelle ; pas de coût, oracle, crédit, allocation
PMR ni callback conservé. Le kernel framework sous vues const/noexcept vérifie
tout le graphe simple/symétrique avant de classer les composantes. Invalides,
capacités non supportées et données absentes déclinent ; pas de faisabilité.
Après une opportunité, la borne entière existante paie toujours ses observations
de paires et publie le maximum des deux bornes complètes. Aucun mode public ajouté.

## Cinq catégories bornées

1. **Kernel indépendant** :1 024 graphes/toutes topologies à cinq acteurs,
   oracle de fermeture transitive/comptage/triangles indépendant, quatre refus
   (étendue, asymétrie, self-loop, bits externes), vide sans lecture/frontière64.
   Clang22/GCC13 mêmes sorties et ASan/UBSan passent. Régression CI active en
   Release, kernel validation10/triangle3/composante3/orchestration6.
2. **Sélection readonly et architecture** :deux layouts56/64, source non copiable,
   identités changées, acteurs actuels/65, snapshot en mots inchangé et travail8/
   unique pool2 048 inchangés/libérés. Collecteur9/choix3 ; oracle18/20 séparé en
   triangle10/comptage4/fermeture12/mask3/compare/dispatch3, fixtures≤15 ; trois
   consommateurs stricts passent. Famille/collecteur/kernel/composition séparés.
3. **Anciens consommateurs et parité** :framework1/CBS11/Recast18 édité dans les
   deux sens/coordination35,Gradle nativeTest/Javadoc/publication passent sur
   les sources finales. Tous les1 480 fichiers natifs suivis sont comparés à
   main, changements limités aux neuf fichiers propriétaires. C++/C/Java
   restent consommateurs des contrats existants ; aucun algorithme Java/ABI ajouté.
4. **Studio réel et ressources** :dix scènes,quatre originaux/six variations
   de corps/ordre/repère, aucune hausse de contrôles/scratch. Tous les contrôles
   sont égaux à la référence ; cinq écarts de scratch−3 592/−56 048/−7 248/
   −3 264/−116 672 octets. Deux12 arrivent, les huit24 restent au million.
   GCC13 final CI et objet réel Studio passent ; main reconstruit via run.ps1,
   construction/import/absence3/3 et capture inspectée. Premier lancement parti
   avant la copie confirmée conservé séparément ; seul launcher-final qualifie
   le produit final, rebuild réel du contrôleur/bibliothèque/Studio dans son log.
5. **Comparatifs contrôlés** :19 benchmarks byte-identiques conservent leurs
   preuves ;navigation-engine modifié passe le contrat absolu et8 rounds avec
   contrôles de référence. Les huit catalogues historiques2/16/64/128,deux sens,
   passent processus/temps natifs/ressources. Gardes10%/5ms inchangés, aucune
   mesure inconclusive acceptée ni gain CPU/global annoncé.

La séparation de l'oracle a révélé un contre-exemple de résolution C++ :sur le
triangle code19, l'appel interne non qualifié choisissait la fonction homonyme
du consommateur via ADL et classait le graphe cyclique sans triangle. La cause
commune est corrigée en qualifiant le helper interne ; aucun cas spécial de
fixture ajouté. Sources/log rouge puis vert sont conservés ; l'oracle homonyme
et les1 024 graphes restent dans CI. Le headless natif est byte-identique après
cette réparation sur son propre type de vue :le screening antérieur reste
valide, puis les dix scènes sont rejouées sur le produit qualifié final.
Refus d'includes du test, première séparation SRP et contre-exemple archivés.

![Ressources natives mesurées](resources.png)

Vert=baisse/égalité, rouge=hausse interdite ; mêmes quotas/axes par métrique.
Le zéro à24 est le compteur saturé, pas une arrivée ou un gain de temps.

![Studio final avec import](studio-import.png)

Le graphe positif est une opportunité de travail, pas un certificat de coût.
L'admissibilité suppose l'objectif dyadique complet et les minima payés ; les
inconnues contribuent0 et les configurations incompatibles gardent la borne
primaire. Rien ne prouve progrès universel, optimum physique ou architecture
globale. Onze tickets/huit refus24,Ground/GPU/streaming restent ouverts ;
Placement.validate35 reste ARCH-001/PLAN-001. Aucun dossier propriétaire vidé.
Prochaine action :étudier les forêts d'identités retenues et leur réutilisation
payée, avec filtre sous contrat/borne complète et budgets inchangés avant tout
raffinement supplémentaire. Ne pas augmenter le quota ni cibler une scène.
