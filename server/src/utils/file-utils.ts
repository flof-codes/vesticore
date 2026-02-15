import { promises as fs } from 'fs';
import { Stats } from 'fs';
import path from 'path';
import { FileStats } from '@/types';

export async function ensureDirectory(dirPath: string): Promise<void> {
  try {
    await fs.access(dirPath);
  } catch {
    await fs.mkdir(dirPath, { recursive: true });
  }
}

export async function fileExists(filePath: string): Promise<boolean> {
  try {
    await fs.access(filePath);
    return true;
  } catch {
    return false;
  }
}

export async function getFileStats(filePath: string): Promise<FileStats> {
  try {
    const stats: Stats = await fs.stat(filePath);
    return {
      size: stats.size,
      created: stats.birthtime,
      modified: stats.mtime,
      accessed: stats.atime,
      isDirectory: stats.isDirectory(),
      isFile: stats.isFile()
    };
  } catch (error) {
    throw new Error(`Failed to get file stats for ${filePath}: ${(error as Error).message}`);
  }
}

export async function readJsonFile<T = any>(filePath: string): Promise<T> {
  try {
    const content = await fs.readFile(filePath, 'utf8');
    return JSON.parse(content) as T;
  } catch (error) {
    throw new Error(`Failed to read JSON file ${filePath}: ${(error as Error).message}`);
  }
}

export async function writeJsonFile<T = any>(filePath: string, data: T): Promise<void> {
  try {
    await ensureDirectory(path.dirname(filePath));
    await fs.writeFile(filePath, JSON.stringify(data, null, 2), 'utf8');
  } catch (error) {
    throw new Error(`Failed to write JSON file ${filePath}: ${(error as Error).message}`);
  }
}

export async function readTextFile(filePath: string, encoding: BufferEncoding = 'utf8'): Promise<string> {
  try {
    return await fs.readFile(filePath, encoding);
  } catch (error) {
    throw new Error(`Failed to read text file ${filePath}: ${(error as Error).message}`);
  }
}

export async function writeTextFile(filePath: string, content: string, encoding: BufferEncoding = 'utf8'): Promise<void> {
  try {
    await ensureDirectory(path.dirname(filePath));
    await fs.writeFile(filePath, content, encoding);
  } catch (error) {
    throw new Error(`Failed to write text file ${filePath}: ${(error as Error).message}`);
  }
}

export async function listFiles(dirPath: string, extension?: string): Promise<string[]> {
  try {
    const files = await fs.readdir(dirPath);
    if (extension) {
      return files.filter(file => file.endsWith(extension));
    }
    return files;
  } catch (error) {
    throw new Error(`Failed to list files in ${dirPath}: ${(error as Error).message}`);
  }
}

export async function listFilesRecursive(dirPath: string, extension?: string): Promise<string[]> {
  const allFiles: string[] = [];
  
  async function traverse(currentPath: string): Promise<void> {
    const items = await fs.readdir(currentPath, { withFileTypes: true });
    
    for (const item of items) {
      const fullPath = path.join(currentPath, item.name);
      
      if (item.isDirectory()) {
        await traverse(fullPath);
      } else if (item.isFile()) {
        if (!extension || item.name.endsWith(extension)) {
          allFiles.push(fullPath);
        }
      }
    }
  }
  
  try {
    await traverse(dirPath);
    return allFiles;
  } catch (error) {
    throw new Error(`Failed to list files recursively in ${dirPath}: ${(error as Error).message}`);
  }
}

export async function deleteFile(filePath: string): Promise<void> {
  try {
    await fs.unlink(filePath);
  } catch (error) {
    throw new Error(`Failed to delete file ${filePath}: ${(error as Error).message}`);
  }
}

export async function deleteDirectory(dirPath: string, recursive: boolean = false): Promise<void> {
  try {
    await fs.rmdir(dirPath, { recursive });
  } catch (error) {
    throw new Error(`Failed to delete directory ${dirPath}: ${(error as Error).message}`);
  }
}

export async function copyFile(source: string, destination: string): Promise<void> {
  try {
    await ensureDirectory(path.dirname(destination));
    await fs.copyFile(source, destination);
  } catch (error) {
    throw new Error(`Failed to copy file from ${source} to ${destination}: ${(error as Error).message}`);
  }
}

export async function moveFile(source: string, destination: string): Promise<void> {
  try {
    await ensureDirectory(path.dirname(destination));
    await fs.rename(source, destination);
  } catch (error) {
    throw new Error(`Failed to move file from ${source} to ${destination}: ${(error as Error).message}`);
  }
}

export function getFileExtension(filePath: string): string {
  return path.extname(filePath).toLowerCase();
}

export function getFileName(filePath: string, includeExtension: boolean = true): string {
  return includeExtension ? path.basename(filePath) : path.parse(filePath).name;
}

export function sanitizeFileName(fileName: string): string {
  // Remove or replace invalid characters for file names
  return fileName
    .replace(/[<>:"/\\|?*]/g, '_')
    .replace(/\s+/g, '_')
    .replace(/_{2,}/g, '_')
    .trim();
}

export async function getDirectorySize(dirPath: string): Promise<number> {
  let totalSize = 0;
  
  try {
    const items = await fs.readdir(dirPath, { withFileTypes: true });
    
    for (const item of items) {
      const fullPath = path.join(dirPath, item.name);
      
      if (item.isDirectory()) {
        totalSize += await getDirectorySize(fullPath);
      } else if (item.isFile()) {
        const stats = await fs.stat(fullPath);
        totalSize += stats.size;
      }
    }
    
    return totalSize;
  } catch (error) {
    throw new Error(`Failed to calculate directory size for ${dirPath}: ${(error as Error).message}`);
  }
}

export default {
  ensureDirectory,
  fileExists,
  getFileStats,
  readJsonFile,
  writeJsonFile,
  readTextFile,
  writeTextFile,
  listFiles,
  listFilesRecursive,
  deleteFile,
  deleteDirectory,
  copyFile,
  moveFile,
  getFileExtension,
  getFileName,
  sanitizeFileName,
  getDirectorySize
};