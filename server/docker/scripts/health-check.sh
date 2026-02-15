#!/bin/bash

# VestiCore Health Check Script
# Comprehensive health check for all services

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Function to print colored output
print_status() {
    echo -e "${GREEN}[OK] $1${NC}"
}

print_warning() {
    echo -e "${YELLOW}[WARN] $1${NC}"
}

print_error() {
    echo -e "${RED}[ERROR] $1${NC}"
}

print_info() {
    echo -e "${BLUE}[INFO] $1${NC}"
}

echo "VestiCore Health Check"
echo "======================"

# Determine which compose file to use
if [ -f "docker-compose.dev.yml" ] && docker-compose -f docker-compose.dev.yml ps 2>/dev/null | grep -q "vesticore-server-dev"; then
    COMPOSE_FILE="docker-compose.dev.yml"
    ENV_TYPE="development"
    SERVER_CONTAINER="vesticore-server-dev"
    POSTGRES_CONTAINER="vesticore-postgres-dev"
    SERVER_PORT="3000"
    POSTGRES_PORT="5433"
elif docker-compose ps 2>/dev/null | grep -q "vesticore-server"; then
    COMPOSE_FILE="docker-compose.yml"
    ENV_TYPE="production"
    SERVER_CONTAINER="vesticore-server"
    POSTGRES_CONTAINER="vesticore-postgres"
    SERVER_PORT="3000"
    POSTGRES_PORT="5432"
else
    print_error "No VestiCore containers found running"
    exit 1
fi

print_info "Checking $ENV_TYPE environment..."

# Check Docker containers
print_info "Checking container status..."

if docker ps | grep -q "$POSTGRES_CONTAINER"; then
    print_status "PostgreSQL container is running"
else
    print_error "PostgreSQL container is not running"
    exit 1
fi

if docker ps | grep -q "$SERVER_CONTAINER"; then
    print_status "VestiCore server container is running"
else
    print_error "VestiCore server container is not running"
    exit 1
fi

# Check PostgreSQL health
print_info "Checking PostgreSQL health..."
if docker-compose -f "$COMPOSE_FILE" exec -T postgres pg_isready -U vesticore > /dev/null 2>&1; then
    print_status "PostgreSQL is ready"
else
    print_error "PostgreSQL is not ready"
    exit 1
fi

# Check server health endpoint
print_info "Checking server health endpoint..."
if curl -f -s "http://localhost:$SERVER_PORT/api/health" > /dev/null; then
    print_status "Server health endpoint is responding"

    # Get health status details
    HEALTH_RESPONSE=$(curl -s "http://localhost:$SERVER_PORT/api/health")
    echo "  Response: $HEALTH_RESPONSE"
else
    print_error "Server health endpoint is not responding"
    exit 1
fi

# Check database connectivity from server
print_info "Checking database connectivity from server..."
if docker-compose -f "$COMPOSE_FILE" exec -T "$SERVER_CONTAINER" node -e "
const { PrismaClient } = require('@prisma/client');
const prisma = new PrismaClient();
prisma.\$connect().then(() => {
  console.log('Database connection successful');
  process.exit(0);
}).catch(err => {
  console.error('Database connection failed:', err.message);
  process.exit(1);
});
" 2>/dev/null; then
    print_status "Database connectivity from server is working"
else
    print_error "Database connectivity from server failed"
    exit 1
fi

# Check data directory
print_info "Checking data directory..."
if docker-compose -f "$COMPOSE_FILE" exec -T "$SERVER_CONTAINER" ls -la /app/data > /dev/null 2>&1; then
    print_status "Data directory is accessible"
else
    print_warning "Data directory check failed"
fi

# Check logs for errors
print_info "Checking recent logs for errors..."
ERROR_COUNT=$(docker-compose -f "$COMPOSE_FILE" logs --tail=50 "$SERVER_CONTAINER" 2>/dev/null | grep -ci "error\|exception\|fail" || echo "0")
if [ "$ERROR_COUNT" -eq 0 ]; then
    print_status "No recent errors found in logs"
else
    print_warning "Found $ERROR_COUNT potential errors in recent logs"
    echo "  Use 'docker-compose -f $COMPOSE_FILE logs $SERVER_CONTAINER' to view details"
fi

# Environment-specific checks
if [ "$ENV_TYPE" = "development" ]; then
    # Check Prisma Studio
    print_info "Checking Prisma Studio..."
    if curl -f -s "http://localhost:5555" > /dev/null 2>&1; then
        print_status "Prisma Studio is accessible at http://localhost:5555"
    else
        print_warning "Prisma Studio is not accessible"
    fi
fi

# Resource usage
print_info "Checking resource usage..."
echo "  Container resource usage:"
docker stats --no-stream --format "table {{.Container}}\t{{.CPUPerc}}\t{{.MemUsage}}\t{{.MemPerc}}" | grep vesticore | sed 's/^/    /' || echo "    No containers found"

echo ""
print_status "Health check completed successfully!"
echo ""

print_info "Service URLs:"
echo "  - Server: http://localhost:$SERVER_PORT"
echo "  - Health: http://localhost:$SERVER_PORT/api/health"
if [ "$ENV_TYPE" = "development" ]; then
    echo "  - Prisma Studio: http://localhost:5555"
fi
echo "  - PostgreSQL: localhost:$POSTGRES_PORT"
