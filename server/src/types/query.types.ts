export interface PaginationParams {
  page?: number;
  limit?: number;
  offset?: number;
}

export interface QueryParams extends PaginationParams {
  search?: string;
  sortBy?: string;
  sortOrder?: 'asc' | 'desc';
  filter?: Record<string, any>;
}

export interface ParticipantQueryParams extends QueryParams {
  ageMin?: number;
  ageMax?: number;
  gender?: string;
  active?: boolean;
}