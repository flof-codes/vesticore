import { Request, Response, NextFunction } from 'express';
import { ErrorResponse } from '@/types';

export class AppError extends Error {
  public readonly statusCode: number;
  public readonly isOperational: boolean;

  constructor(message: string, statusCode: number = 500) {
    super(message);
    this.statusCode = statusCode;
    this.isOperational = true;

    Object.setPrototypeOf(this, AppError.prototype);
    Error.captureStackTrace(this, this.constructor);
  }
}

export interface AsyncHandler<T = Response> {
  (req: Request, res: Response, next: NextFunction): Promise<T>;
}

export function handleAsyncError<T = Response>(
  fn: AsyncHandler<T>
): (req: Request, res: Response, next: NextFunction) => void {
  return (req: Request, res: Response, next: NextFunction): void => {
    Promise.resolve(fn(req, res, next)).catch(next);
  };
}

interface PrismaError extends Error {
  code?: string;
  meta?: {
    target?: string[];
    field_name?: string;
    table?: string;
  };
}

function isPrismaError(error: unknown): error is PrismaError {
  return typeof error === 'object' && error !== null && 'code' in error;
}

export function globalErrorHandler(
  err: Error | AppError | PrismaError,
  req: Request,
  res: Response,
  _next: NextFunction
): void {
  let statusCode = 500;
  let message = 'Internal Server Error';

  // Handle custom AppError
  if (err instanceof AppError) {
    statusCode = err.statusCode;
    message = err.message;
  }
  // Handle Prisma errors
  else if (isPrismaError(err)) {
    switch (err.code) {
      case 'P2002':
        statusCode = 400;
        message = 'Duplicate entry found';
        if (err.meta?.target) {
          message += ` for ${err.meta.target.join(', ')}`;
        }
        break;
      case 'P2025':
        statusCode = 404;
        message = 'Record not found';
        break;
      case 'P2003':
        statusCode = 400;
        message = 'Foreign key constraint failed';
        break;
      case 'P2014':
        statusCode = 400;
        message = 'Invalid ID provided';
        break;
      case 'P2021':
        statusCode = 404;
        message = 'Table does not exist';
        break;
      case 'P2022':
        statusCode = 404;
        message = 'Column does not exist';
        break;
      default:
        console.error('Unhandled Prisma error:', err);
        message = 'Database error occurred';
    }
  }
  // Handle validation errors
  else if (err.name === 'ValidationError') {
    statusCode = 400;
    message = err.message;
  }
  // Handle JWT errors
  else if (err.name === 'JsonWebTokenError') {
    statusCode = 401;
    message = 'Invalid token';
  }
  else if (err.name === 'TokenExpiredError') {
    statusCode = 401;
    message = 'Token expired';
  }
  // Default error handling
  else {
    message = err.message || 'Something went wrong';
  }

  // Log error in development
  if (process.env.NODE_ENV === 'development') {
    console.error('Error Details:', {
      name: err.name,
      message: err.message,
      stack: err.stack,
      url: req.url,
      method: req.method,
      body: req.body,
      params: req.params,
      query: req.query
    });
  }

  const errorResponse: ErrorResponse = {
    error: message,
    message,
    statusCode,
    timestamp: new Date().toISOString(),
    path: req.originalUrl,
    ...(process.env.NODE_ENV === 'development' && { 
      stack: err.stack,
      details: isPrismaError(err) ? err.meta : undefined
    })
  };

  res.status(statusCode).json(errorResponse);
}

export function notFoundHandler(req: Request, res: Response): void {
  const errorResponse: ErrorResponse = {
    error: 'Route not found',
    message: `Route ${req.method} ${req.originalUrl} not found`,
    statusCode: 404,
    timestamp: new Date().toISOString(),
    path: req.originalUrl
  };

  res.status(404).json(errorResponse);
}