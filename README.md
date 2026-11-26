# Assist Core

Assist Core contains the two foundations shared by every ASSIST application: the live component graph and its persistent representation.

## Modules

- **`assist_core`** defines nodes, typed data, links, signals, tasks, contexts, factories and scheduling.
- **`assist_ast`** represents graphs independently of a file syntax so they can be loaded, saved and transformed.

Together they let graphical editors, scripts and domain plugins manipulate the same explicit application model.
