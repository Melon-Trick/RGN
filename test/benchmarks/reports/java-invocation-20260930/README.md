# Mécanisme FFM indépendant

Base `ff646c05`, Windows ARM64, JDK 25, 30 septembre 2026.

Extraction des deux résolveurs `bind`, des trois signatures, des trois appels
typés et de leur invocation commune dans `framework/invocation/NativeDowncalls`.
Corps conservés ; imports statiques chez le consommateur. Aucune dépendance SDK
autorisée dans ce framework par la garde des packages.

Le contrat Java indépendant d'une bibliothèque native vérifie l'identité des
exceptions runtime et des erreurs, la cause des exceptions vérifiées et les
retours entier/long sans réduction. Six contrôles CTest, contrats Java, FFM,
Spotless, Javadoc et publication locale passent en **44,07 s**.
[Logs complets](validation.zip).

Le bootstrap, la traduction des statuts et les appels métier restent à séparer.
Pas de modification native ni de mesure de performance revendiquée.
