# CyRevision 0.1.39 Alpha

CyMCPSDK 0.8.0 anime désormais le registre commun de l'assistant, du CLI et de MCP.
Le Code Mode embarqué et l'index documentaire sont activés par défaut. Les agents
découvrent les catégories, chargent les seuls schémas nécessaires, enchaînent des
opérations dans l'application et filtrent les résultats conservés avec un grep
natif, du contexte et de la pagination.

Le guide IA et les textes anglais/français du manuel sont des ressources MCP
lisibles. Les documents s'ouvrent uniquement à la demande. QuickJS-NG est intégré
statiquement ; les traces CyInsight facultatives partagent une session appartenant
à l'application avec des noms statiques.

Utilisez `--no-code-mode` ou `--no-documentation` dans le CLI, ou les contrôles
MCP and optimizations de l'assistant suivis de Restart SDK runtime. Profils
d'accès, droits, confirmations, annulation et propriété des ressources restent
appliqués. Voir le [guide d'intégration](cymcp-080-integration.md).

Les paquets Windows x64 et Linux x64 sont compilés localement. Le statut alpha,
les limites de plateformes et la vérification des mises à jour GitHub/HTTPS avec
SHA-256 restent applicables.
