# Progress Tracking System Specification

> 🚧 **Design Document**: This describes the target architecture for progress tracking features.

**Status:** Draft
**Last Updated:** 2025-06-15

## Overview

Progress tracking provides users with motivation and feedback through streaks, personal improvement metrics, and global comparisons. The system uses running statistics stored server-side for efficiency, with some calculations performed app-side.

## Metrics Summary

| Metric | Description | User Value |
|--------|-------------|------------|
| Daily Streak | Consecutive days with any exercise | Motivation |
| Weekly Streak | Consecutive weeks with any exercise | Long-term motivation |
| Personal Average | User's historical average SD for an exercise | Personal progress |
| Within-Session Improvement | Improvement during current session (2h window) | Immediate feedback |
| Global Comparison | Percentile vs all users for an exercise | Social motivation |
| Stability Rating | Categorical assessment of current stability | Simple feedback |

## Data Model

### Server-Side Tables

#### ExerciseGlobalStats

Aggregated statistics across all users for each exercise.

```typescript
ExerciseGlobalStats {
  exerciseId: number           // Primary key - matches exercises regardless of version

  // Running statistics for percentile calculation
  sumSD: number                // Sum of all combined SD values
  sumSDSquared: number         // Sum of SD² for variance calculation
  sampleCount: number          // Total sessions across all users

  lastUpdatedAt: DateTime      // When stats were last updated
}

// Computed properties (derived, not stored)
averageSD = sumSD / sampleCount
variance = (sumSDSquared / sampleCount) - (averageSD)²
standardDeviation = sqrt(variance)
```

**Why store sum and sumSquared?**
- Enables incremental updates without reprocessing all sessions
- Supports computing average and standard deviation for percentile calculation
- Formula: `percentile = (1 - normalCDF((userSD - avgSD) / globalSD)) * 100`

#### ExerciseUserStats

Per-user statistics for each exercise they've performed.

```typescript
ExerciseUserStats {
  odUserId: number             // Composite primary key
  odExerciseId: number          // Composite primary key

  // Running statistics
  sumSD: number                // Sum of user's SD values for this exercise
  sumSDSquared: number         // Sum of SD² for variance
  sampleCount: number          // User's session count for this exercise

  lastSessionDate: DateTime    // For exercise-specific streak tracking (future)
  lastUpdatedAt: DateTime
}

// Computed properties
averageSD = sumSD / sampleCount
standardDeviation = sqrt((sumSDSquared / sampleCount) - (averageSD)²)
```

#### UserStreakStats

Global streak tracking per user (cross-device consistent).

```typescript
UserStreakStats {
  odUserId: number              // Primary key

  currentDailyStreak: number   // Consecutive days with any exercise
  currentWeeklyStreak: number  // Consecutive weeks with any exercise
  lastActivityDate: DateTime   // Date of last completed session

  // Personal bests (optional, for gamification)
  longestDailyStreak: number
  longestWeeklyStreak: number

  lastUpdatedAt: DateTime
}
```

### App-Side Models

#### ProgressMetrics

Complete progress data for UI display.

```dart
class ProgressMetrics {
  final StreakMetrics streaks;
  final ExerciseProgressMetrics? exerciseProgress;  // null if no exercise context
  final StabilityRating stabilityRating;
}
```

#### StreakMetrics

```dart
class StreakMetrics {
  final int dailyStreak;
  final int weeklyStreak;
  final DateTime? lastActivityDate;

  // Personal bests
  final int longestDailyStreak;
  final int longestWeeklyStreak;
}
```

#### ExerciseProgressMetrics

```dart
class ExerciseProgressMetrics {
  final int exerciseId;

  // Personal stats (from ExerciseUserStats)
  final double personalAverageSD;
  final double personalStandardDeviation;
  final int personalSessionCount;

  // Current session comparison
  final double currentSD;
  final double vsPersonalAveragePercent;  // Negative = better than average

  // Within-session improvement (calculated app-side)
  final double? sessionStartSD;
  final double? sessionLatestSD;
  final double? withinSessionImprovementPercent;  // null if < 2 sessions in window

  // Global comparison (from ExerciseGlobalStats)
  final GlobalComparison? globalComparison;
}
```

#### GlobalComparison

```dart
class GlobalComparison {
  final double globalAverageSD;
  final double globalStandardDeviation;
  final int globalSampleCount;
  final double userPercentile;  // 0-100, higher = better (lower SD)
  final DateTime statsAsOf;
}
```

#### StabilityRating

```dart
enum StabilityRating {
  veryStable,    // Combined SD < 1.0°
  stable,        // Combined SD 1.0° - 2.0°
  moderate,      // Combined SD 2.0° - 3.5°
  needsWork,     // Combined SD > 3.5°
}
```

**Threshold Rationale:** These thresholds are initial estimates and should be validated with real research data. They may need adjustment based on:
- Exercise type (balance vs stabilization jump)
- Population norms
- Clinical significance

## Calculation Logic

### Exercise Matching

**Current implementation:** Match by `exerciseId` only (version-independent).

**Future extensibility:** The data model supports broader matching criteria:

```typescript
// Future: Multiple matching dimensions
ExerciseGlobalStats {
  id: number

  // Matching criteria (nullable = any)
  exerciseId: number?          // Exact exercise match
  activityType: ActivityType?  // BALANCE, WALK, STABILIZATION_JUMP
  baseStance: BaseStanceType?  // TWO_FEET, TANDEM, SINGLE_LEG, etc.
  eyesCondition: EyesCondition? // OPEN, CLOSED

  // Stats fields...
}

// Query priority:
// 1. Exact exerciseId match
// 2. Activity + stance + eyes match
// 3. Activity + stance match
// 4. Activity only match
```

### Streak Calculation

**Daily Streak:**
1. Get date of last activity
2. If last activity was today or yesterday, start counting
3. Count consecutive days backwards until a gap is found

**Weekly Streak:**
1. Get ISO week of last activity
2. If last activity was this week or last week, start counting
3. Count consecutive weeks backwards until a gap is found

**Update Logic (on session upload):**

```typescript
function updateStreaks(userId: number, sessionDate: DateTime) {
  const stats = await getUserStreakStats(userId);
  const today = sessionDate.toDateOnly();
  const lastDate = stats?.lastActivityDate?.toDateOnly();

  if (!stats) {
    // First session ever
    return createUserStreakStats({
      userId,
      currentDailyStreak: 1,
      currentWeeklyStreak: 1,
      lastActivityDate: sessionDate,
      longestDailyStreak: 1,
      longestWeeklyStreak: 1,
    });
  }

  const daysSinceLast = daysBetween(lastDate, today);

  let newDailyStreak: number;
  if (daysSinceLast === 0) {
    // Same day, no change
    newDailyStreak = stats.currentDailyStreak;
  } else if (daysSinceLast === 1) {
    // Consecutive day
    newDailyStreak = stats.currentDailyStreak + 1;
  } else {
    // Streak broken
    newDailyStreak = 1;
  }

  // Similar logic for weekly streak...

  return updateUserStreakStats({
    userId,
    currentDailyStreak: newDailyStreak,
    currentWeeklyStreak: newWeeklyStreak,
    lastActivityDate: sessionDate,
    longestDailyStreak: Math.max(stats.longestDailyStreak, newDailyStreak),
    longestWeeklyStreak: Math.max(stats.longestWeeklyStreak, newWeeklyStreak),
  });
}
```

### Personal Average Comparison

```dart
double calculateVsPersonalAverage(double currentSD, double personalAverageSD) {
  if (personalAverageSD == 0) return 0;
  return ((currentSD - personalAverageSD) / personalAverageSD) * 100;
}

// Result interpretation:
// -15% means current SD is 15% lower (better) than personal average
// +10% means current SD is 10% higher (worse) than personal average
```

### Within-Session Improvement

Calculated app-side from sessions in the last 2 hours for the same exercise.

```dart
double? calculateWithinSessionImprovement(
  List<Session> recentSessions,  // Same exerciseId, last 2 hours
) {
  if (recentSessions.length < 2) return null;

  final sorted = recentSessions.sortedBy((s) => s.recordingStartTime);
  final firstSD = SessionUtils.calculateCombinedSD(sorted.first);
  final latestSD = SessionUtils.calculateCombinedSD(sorted.last);

  if (firstSD == 0) return null;
  return ((latestSD - firstSD) / firstSD) * 100;
}

// Result interpretation:
// -20% means improved by 20% during the session
// +5% means got 5% worse during the session
```

### Global Percentile

```dart
double calculatePercentile(
  double userSD,
  double globalAverageSD,
  double globalStandardDeviation,
) {
  if (globalStandardDeviation <= 0) return 50.0;  // Default to middle

  // Z-score: how many SDs away from mean
  final zScore = (userSD - globalAverageSD) / globalStandardDeviation;

  // Convert to percentile (lower SD = better = higher percentile)
  // normalCDF gives probability of being below this z-score
  // We invert because lower SD is better
  return (1 - normalCDF(zScore)) * 100;
}

// normalCDF implementation (approximation)
double normalCDF(double x) {
  const a1 =  0.254829592;
  const a2 = -0.284496736;
  const a3 =  1.421413741;
  const a4 = -1.453152027;
  const a5 =  1.061405429;
  const p  =  0.3275911;

  final sign = x < 0 ? -1 : 1;
  x = x.abs() / sqrt(2);

  final t = 1.0 / (1.0 + p * x);
  final y = 1.0 - (((((a5 * t + a4) * t) + a3) * t + a2) * t + a1) * t * exp(-x * x);

  return 0.5 * (1.0 + sign * y);
}
```

### Stability Rating

```dart
StabilityRating evaluateStability(double combinedSD) {
  if (combinedSD < 1.0) return StabilityRating.veryStable;
  if (combinedSD < 2.0) return StabilityRating.stable;
  if (combinedSD < 3.5) return StabilityRating.moderate;
  return StabilityRating.needsWork;
}
```

## Server Update Flow

### On Session Upload

```typescript
async function onSessionUploaded(session: Session) {
  const combinedSD = calculateCombinedSD(session);
  const exerciseId = session.exercise.exerciseId;
  const userId = session.userId;
  const sessionDate = session.recordingStartTime;

  // Update all stats in parallel
  await Promise.all([
    updateExerciseGlobalStats(exerciseId, combinedSD),
    updateExerciseUserStats(userId, exerciseId, combinedSD, sessionDate),
    updateUserStreakStats(userId, sessionDate),
  ]);
}

async function updateExerciseGlobalStats(exerciseId: number, sessionSD: number) {
  await db.exerciseGlobalStats.upsert({
    where: { exerciseId },
    create: {
      exerciseId,
      sumSD: sessionSD,
      sumSDSquared: sessionSD * sessionSD,
      sampleCount: 1,
      lastUpdatedAt: new Date(),
    },
    update: {
      sumSD: { increment: sessionSD },
      sumSDSquared: { increment: sessionSD * sessionSD },
      sampleCount: { increment: 1 },
      lastUpdatedAt: new Date(),
    },
  });
}

async function updateExerciseUserStats(
  userId: number,
  exerciseId: number,
  sessionSD: number,
  sessionDate: DateTime,
) {
  await db.exerciseUserStats.upsert({
    where: { odUserId_odExerciseId: { odUserId: odUserId, odExerciseId: odExerciseId } },
    create: {
      odUserId: odUserId,
      odExerciseId: odExerciseId,
      sumSD: sessionSD,
      sumSDSquared: sessionSD * sessionSD,
      sampleCount: 1,
      lastSessionDate: sessionDate,
      lastUpdatedAt: new Date(),
    },
    update: {
      sumSD: { increment: sessionSD },
      sumSDSquared: { increment: sessionSD * sessionSD },
      sampleCount: { increment: 1 },
      lastSessionDate: sessionDate,
      lastUpdatedAt: new Date(),
    },
  });
}
```

## API Endpoints

### Get Progress Stats

Bundled endpoint for efficiency - fetches all stats needed for progress display.

```typescript
GET /api/progress?userId=123&exerciseIds=1,2,3

Response: {
  streaks: {
    currentDailyStreak: 5,
    currentWeeklyStreak: 3,
    lastActivityDate: "2025-06-15T14:30:00Z",
    longestDailyStreak: 12,
    longestWeeklyStreak: 8,
  },
  exerciseStats: {
    user: [
      {
        exerciseId: 1,
        averageSD: 2.1,
        standardDeviation: 0.5,
        sampleCount: 12,
        lastSessionDate: "2025-06-15T14:30:00Z",
      },
      // ...
    ],
    global: [
      {
        exerciseId: 1,
        averageSD: 2.3,
        standardDeviation: 0.8,
        sampleCount: 150,
        lastUpdatedAt: "2025-06-15T12:00:00Z",
      },
      // ...
    ],
  },
}
```

### Get Global Stats Only

For exercises user hasn't done but wants to see global benchmarks.

```typescript
GET /api/exercises/global-stats?exerciseIds=1,2,3

Response: {
  stats: [
    {
      exerciseId: 1,
      averageSD: 2.3,
      standardDeviation: 0.8,
      sampleCount: 150,
      lastUpdatedAt: "2025-06-15T12:00:00Z",
    },
    // ...
  ],
}
```

### Get User Exercise Stats

```typescript
GET /api/users/:userId/exercise-stats?exerciseIds=1,2,3

Response: {
  stats: [
    {
      exerciseId: 1,
      averageSD: 2.1,
      standardDeviation: 0.5,
      sampleCount: 12,
      lastSessionDate: "2025-06-15T14:30:00Z",
    },
    // ...
  ],
}
```

## Calculation Locations Summary

| Metric | Calculated At | Data Source |
|--------|---------------|-------------|
| Daily/Weekly Streak | Server | UserStreakStats table |
| Personal Average SD | Server | ExerciseUserStats table |
| Personal SD of SDs | Server | ExerciseUserStats table |
| Within-Session Improvement | App | Recent sessions in memory |
| Global Average SD | Server | ExerciseGlobalStats table |
| Global Percentile | App | From global stats + current SD |
| Stability Rating | App | Current session SD only |

## Privacy Considerations

- Global statistics are fully anonymized aggregates
- No individual user data is exposed through global endpoints
- User-specific endpoints require authentication
- Percentile shows relative position without revealing other users' data

## Future Enhancements

### Broader Exercise Matching
- Match by activity type, stance, conditions
- Hierarchical fallback for comparison groups

### Additional Metrics
- Personal best tracking
- Improvement rate (slope of progress over time)
- Consistency score (inverse of SD variance)
- Exercise-specific streaks

### Gamification
- Achievements/badges for milestones
- Streak rewards
- Leaderboards (opt-in)

### Analytics
- Progress reports over time periods
- Comparison across exercise types
- Identification of strengths/weaknesses

## Database Schema (Prisma)

```prisma
model ExerciseGlobalStats {
  exerciseId    Int      @id
  sumSD         Float    @default(0)
  sumSDSquared  Float    @default(0)
  sampleCount   Int      @default(0)
  lastUpdatedAt DateTime @updatedAt
}

model ExerciseUserStats {
  odUserId         Int
  odExerciseId     Int
  sumSD           Float    @default(0)
  sumSDSquared    Float    @default(0)
  sampleCount     Int      @default(0)
  lastSessionDate DateTime?
  lastUpdatedAt   DateTime @updatedAt

  @@id([odUserId, odExerciseId])
  @@index([odUserId])
  @@index([odExerciseId])
}

model UserStreakStats {
  odUserId             Int      @id
  currentDailyStreak  Int      @default(0)
  currentWeeklyStreak Int      @default(0)
  lastActivityDate    DateTime?
  longestDailyStreak  Int      @default(0)
  longestWeeklyStreak Int      @default(0)
  lastUpdatedAt       DateTime @updatedAt
}
```

## Implementation Checklist

- [ ] Create database tables (Prisma migration)
- [ ] Implement server-side update logic on session upload
- [ ] Create API endpoints
- [ ] Implement app-side ProgressMetrics model
- [ ] Implement app-side calculations (within-session, percentile, stability rating)
- [ ] Create ProgressService in app
- [ ] Design and implement progress UI components
- [ ] Add progress display to session results page
- [ ] Add progress dashboard/overview page
- [ ] Validate stability rating thresholds with research data
- [ ] Add unit tests for all calculations
