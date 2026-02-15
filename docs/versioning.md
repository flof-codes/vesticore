# VestiCore Versioning Guide

> Last Updated: 2025-01-23
> Status: Design Phase - Pre-Implementation

## Overview

VestiCore uses two distinct versioning strategies depending on the entity type:

1. **Semantic Versioning** (String "x.y.z") - For system components and protocols
2. **Integer Versioning** (Integer counter) - For user-created data entities

## Semantic Versioning (String Format)

Semantic versions follow the format `"major.minor.patch"` and are used for system-level components. These versions are **documentation-only** and not enforced programmatically in the current implementation.

### System Components with Semantic Versions

#### Hardware Version
- **What**: Physical PCB board revision
- **Format**: `"major.minor.patch"` (e.g., `"2.1.0"`)
- **Increment When**:
  - Major: Breaking hardware changes (incompatible with previous firmware)
  - Minor: New features or capabilities added
  - Patch: Bug fixes, minor corrections

#### Device Interface Protocol Version
- **What**: JSON configuration format schema
- **Format**: `"major.minor"` (e.g., `"1.0"`)
- **Location**: `protocolSchemaVersion` field in ExerciseConfig JSON
- **Default**: `"1.0"` if omitted
- **Increment When**:
  - Major: Breaking changes (removed/renamed fields, changed semantics)
  - Minor: New features added (new optional fields, new capabilities)
- **Current Version**: `"1.0"`
- **Notes**:
  - Firmware assumes `"1.0"` if `protocolSchemaVersion` is missing
  - No enforcement or validation currently implemented
  - Devices attempt to parse all versions

#### Firmware Version
- **What**: ESP32 firmware release
- **Format**: `"major.minor.patch"` (e.g., `"3.2.1"`)
- **Increment When**:
  - Major: Breaking changes to device interface or behavior
  - Minor: New features, new capabilities
  - Patch: Bug fixes, performance improvements

#### App Version
- **What**: Flutter application release
- **Format**: `"major.minor.patch"` (e.g., `"1.5.0"`)
- **Increment When**:
  - Major: Breaking changes, major UI redesign
  - Minor: New features, new study types
  - Patch: Bug fixes, minor improvements

#### Server Version
- **What**: Node.js backend release
- **Format**: `"major.minor.patch"` (e.g., `"2.0.0"`)
- **Increment When**:
  - Major: Breaking API changes, schema migrations
  - Minor: New endpoints, new features
  - Patch: Bug fixes, performance improvements

## Integer Versioning (Data Entities)

Integer versions are used for user-created content and follow a composite key pattern with automatic increment rules.

### Exercise Versioning

**Composite Primary Key:** `(exerciseId, version)`

**Versioning Rules:**

1. **Update in place** when Exercise has:
   - No active Program references
   - No Session executions
   - Action: Modify existing row (same exerciseId, same version)

2. **Create new version** when Exercise has:
   - Active Program references OR
   - Executed Sessions exist
   - Action: Insert new row (same exerciseId, increment version)

**Finding Latest Version:**

```sql
SELECT * FROM Exercise
WHERE exerciseId = ?
ORDER BY version DESC
LIMIT 1
```

**Version Snapshot Semantics:**
- Programs store `(exerciseId, version)` tuple when referencing exercises
- Exercise changes don't affect existing Programs (immutable reference)
- Sessions always link to specific exercise version used during execution

### Program Versioning

**Same strategy as Exercise:**

- Composite key: `(programId, version)`
- Increment version when Program is published/shared
- Draft changes update in place until published

**Version Snapshot Semantics:**
- When Program references Exercise, it stores `(exerciseId, version)` tuple
- Exercise changes don't affect existing Programs (immutable reference)
- New Program version = complete configuration snapshot

**Retention Policy:**
- Keep all versions with active Session references
- Cleanup orphaned versions (no Sessions, not latest)

## ExerciseConfig Versioning Strategy

**ExerciseConfig uses neither versioning strategy** - it follows an **immutable template pattern**.

### Immutable Template Pattern

ExerciseConfig entities are:
- **Create-only**: New instance created for any configuration change
- **Never updated**: No in-place modifications
- **Referenced by ID only**: Exercises reference `deviceConfigId` (no version field needed)
- **Automatically preserved**: Historical exercises keep their original configs

### Why Immutable?

1. **Simplicity**: No version tracking overhead
2. **Data Integrity**: Past research sessions always reference original configuration
3. **Reusability**: Multiple exercises can share identical configs
4. **Clarity**: No ambiguity about which config version was used

### ExerciseConfig Lifecycle

**Creation:**
```
Manager creates Exercise → Define ExerciseConfig → New ExerciseConfig entity created
```

**Reuse:**
```
Manager creates another Exercise → Reuse existing ExerciseConfig → Reference same deviceConfigId
```

**Modification:**
```
Manager wants to change audio gain:
1. Create new ExerciseConfig with modified settings
2. New Exercise references new deviceConfigId
3. Old Exercise still references old deviceConfigId (unchanged)
```

### Database Schema

```sql
CREATE TABLE exercise_configs (
  id INT PRIMARY KEY,
  name VARCHAR,
  description VARCHAR,
  countdown_sec INT,
  repetitions INT,
  -- ... other fields
  created_at TIMESTAMP DEFAULT NOW()
);

CREATE TABLE exercises (
  exercise_id INT,
  version INT,
  exercise_config_id INT REFERENCES exercise_configs(id),
  -- ... other fields
  PRIMARY KEY (exercise_id, version)
);
```

**Key Points:**
- No `version` field in `exercise_configs` table
- Exercises reference by `exercise_config_id` only
- Old exercises automatically preserved when new ExerciseConfig created

## Protocol Version Field in JSON

The `protocolSchemaVersion` field in ExerciseConfig JSON refers to the **Device Interface Protocol JSON Schema Version**, not the ExerciseConfig entity version.

### Example:

```json
{
  "protocolSchemaVersion": "1.0",
  "name": "Balance Test",
  "countdown_sec": 3,
  "segments": [...]
}
```

**Interpretation:**
- `"protocolSchemaVersion": "1.0"` = This JSON follows protocol schema version 1.0
- NOT related to Exercise versioning (integer)
- NOT related to ExerciseConfig entity versioning (none)
- Indicates JSON format schema only

### Current Implementation

- **Default**: Assumes `"1.0"` if field omitted
- **Validation**: None (documentation only)
- **Firmware**: Ignores field, attempts to parse all versions
- **Future**: May add validation for forward compatibility

## Summary Table

| Entity/Component | Versioning Type | Format | Purpose |
|-----------------|-----------------|--------|---------|
| Hardware | Semantic | "x.y.z" | PCB revision tracking |
| Device Protocol | Semantic | "x.y" | JSON schema version |
| Firmware | Semantic | "x.y.z" | ESP32 software release |
| App | Semantic | "x.y.z" | Flutter app release |
| Server | Semantic | "x.y.z" | Backend release |
| Exercise | Integer | (id, version) | User content revision |
| Program | Integer | (id, version) | User content revision |
| ExerciseConfig | None | - | Immutable template |

## Version Relationships

```
Program (id: 123, version: 2)
  └─> Exercise (id: 456, version: 3)
       └─> ExerciseConfig (id: 789)
            └─> Protocol Version "1.0" (in JSON)
```

- Program version 2 snapshots Exercise at version 3
- Exercise version 3 references immutable ExerciseConfig 789
- ExerciseConfig 789 uses Protocol Version "1.0" schema
- All versions independent and immutable once created

## Future Considerations

### Protocol Version Enforcement
When adding validation for protocol versions:
- Firmware logs unknown versions
- Attempts to parse anyway (forward compatibility)
- Rejects only if parsing fails
- Provides clear error messages with version mismatch details

### ExerciseConfig Versioning
If future requirements demand ExerciseConfig versioning:
- Consider composite key `(deviceConfigId, version)` like Exercise/Program
- Update Exercise references to include version tuple
- Migration path: all existing configs become version 1
- **Current decision**: Not needed, maintain immutable pattern

## References

- Exercise/Program versioning details: `docs/vision-details.md` (lines 24-73)
- ExerciseConfig immutability rationale: `docs/vision-details.md` (line 633)
- Protocol JSON format: `docs/device-interface/device-config.md`
- Domain model: `docs/class-diagram.md`
