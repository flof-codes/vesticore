import { createObjectCsvWriter } from 'csv-writer';
import { CsvExportOptions } from '@/types';

export interface CsvHeader {
  id: string;
  title: string;
}

export interface CsvDataPoint {
  timestamp_ms: number;
  real_time?: string | null;
  pitch_deg: number;
  roll_deg: number;
  yaw_deg: number;
}

export interface ModeTransition {
  timestamp: number;
  from_mode: string;
  to_mode: string;
  metadata?: Record<string, any>;
}

export interface ParsedMetadata {
  [key: string]: string;
}

export function parseMetadata(metadataStr: string): ParsedMetadata {
  const metadata: ParsedMetadata = {};
  const lines = metadataStr.split('\n');

  for (const line of lines) {
    if (line.startsWith('# ')) {
      const content = line.substring(2);
      const colonIndex = content.indexOf(':');
      if (colonIndex !== -1) {
        const key = content.substring(0, colonIndex).trim();
        const value = content.substring(colonIndex + 1).trim();
        metadata[key] = value;
      }
    }
  }

  return metadata;
}

export function parseModeTransitions(dataStr: string): ModeTransition[] {
  const transitions: ModeTransition[] = [];
  const lines = dataStr.split('\n');

  for (const line of lines) {
    if (line.startsWith('# MODE_TRANSITION:')) {
      const transitionData = line.substring(18).trim();
      try {
        const parsed = JSON.parse(transitionData) as ModeTransition;
        transitions.push(parsed);
      } catch (error) {
        console.warn('Failed to parse mode transition:', transitionData, error);
      }
    }
  }

  return transitions;
}

export function processDataForCSV(dataStr: string, metadata: ParsedMetadata): CsvDataPoint[] {
  const lines = dataStr.split('\n');
  const csvData: CsvDataPoint[] = [];
  let recordingStartTime: Date | null = null;

  // Parse recording start time from metadata
  if (metadata.recording_start_time) {
    recordingStartTime = new Date(metadata.recording_start_time);
  }

  for (const line of lines) {
    if (line.trim() && !line.startsWith('#')) {
      const parts = line.split(',');
      if (parts.length >= 4) {
        const timestamp = parseInt(parts[0] || '0', 10);
        const pitch = parseFloat(parts[1] || '0');
        const roll = parseFloat(parts[2] || '0');
        const yaw = parseFloat(parts[3] || '0');

        // Validate parsed numbers
        if (isNaN(timestamp) || isNaN(pitch) || isNaN(roll) || isNaN(yaw)) {
          console.warn('Invalid data in line:', line);
          continue;
        }

        let realTime: string | null = null;
        if (recordingStartTime) {
          const realTimeDate = new Date(recordingStartTime.getTime() + timestamp);
          realTime = realTimeDate.toISOString();
        }

        csvData.push({
          timestamp_ms: timestamp,
          real_time: realTime,
          pitch_deg: pitch,
          roll_deg: roll,
          yaw_deg: yaw
        });
      }
    }
  }

  return csvData;
}

export async function writeCsvFile(
  filePath: string, 
  data: CsvDataPoint[], 
  options: CsvExportOptions = {}
): Promise<void> {
  const {
    encoding = 'utf8'
  } = options;

  const headers: CsvHeader[] = [
    { id: 'timestamp_ms', title: 'timestamp_ms' },
    { id: 'pitch_deg', title: 'pitch_deg' },
    { id: 'roll_deg', title: 'roll_deg' },
    { id: 'yaw_deg', title: 'yaw_deg' }
  ];

  // Include real_time column if any data point has it
  const hasRealTime = data.some(point => point.real_time !== null && point.real_time !== undefined);
  if (hasRealTime) {
    headers.splice(1, 0, { id: 'real_time', title: 'real_time' });
  }

  try {
    const csvWriter = createObjectCsvWriter({
      path: filePath,
      header: headers,
      encoding: encoding as BufferEncoding
    });

    await csvWriter.writeRecords(data);
  } catch (error) {
    throw new Error(`Failed to write CSV file ${filePath}: ${(error as Error).message}`);
  }
}

export async function writeGenericCsvFile<T extends Record<string, any>>(
  filePath: string,
  data: T[],
  headers: CsvHeader[],
  options: CsvExportOptions = {}
): Promise<void> {
  const {
    encoding = 'utf8'
  } = options;

  try {
    const csvWriter = createObjectCsvWriter({
      path: filePath,
      header: headers,
      encoding: encoding as BufferEncoding
    });

    await csvWriter.writeRecords(data);
  } catch (error) {
    throw new Error(`Failed to write generic CSV file ${filePath}: ${(error as Error).message}`);
  }
}

export function validateCsvData(data: CsvDataPoint[]): { valid: boolean; errors: string[] } {
  const errors: string[] = [];

  if (!Array.isArray(data)) {
    errors.push('Data must be an array');
    return { valid: false, errors };
  }

  if (data.length === 0) {
    errors.push('Data array cannot be empty');
    return { valid: false, errors };
  }

  for (let i = 0; i < data.length; i++) {
    const point = data[i];
    
    if (!point) {
      errors.push(`Data point at index ${i} is undefined or null`);
      continue;
    }
    
    if (typeof point.timestamp_ms !== 'number' || isNaN(point.timestamp_ms)) {
      errors.push(`Invalid timestamp_ms at index ${i}: ${point.timestamp_ms}`);
    }
    
    if (typeof point.pitch_deg !== 'number' || isNaN(point.pitch_deg)) {
      errors.push(`Invalid pitch_deg at index ${i}: ${point.pitch_deg}`);
    }
    
    if (typeof point.roll_deg !== 'number' || isNaN(point.roll_deg)) {
      errors.push(`Invalid roll_deg at index ${i}: ${point.roll_deg}`);
    }
    
    if (typeof point.yaw_deg !== 'number' || isNaN(point.yaw_deg)) {
      errors.push(`Invalid yaw_deg at index ${i}: ${point.yaw_deg}`);
    }
  }

  return { valid: errors.length === 0, errors };
}

export function getTimestampRange(data: CsvDataPoint[]): { min: number; max: number; duration: number } | null {
  if (data.length === 0) return null;

  const timestamps = data.map(point => point.timestamp_ms);
  const min = Math.min(...timestamps);
  const max = Math.max(...timestamps);
  
  return {
    min,
    max,
    duration: max - min
  };
}

export default {
  parseMetadata,
  parseModeTransitions,
  processDataForCSV,
  writeCsvFile,
  writeGenericCsvFile,
  validateCsvData,
  getTimestampRange
};