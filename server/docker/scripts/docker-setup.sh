#!/bin/bash

# VestiCore Docker Setup Script
# Automates the setup of Docker environment for VestiCore server

set -e

echo "VestiCore Docker Setup"
echo "======================"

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

# Check if Docker is installed
if ! command -v docker &> /dev/null; then
    print_error "Docker is not installed. Please install Docker first."
    exit 1
fi

# Check if Docker Compose is installed
if ! command -v docker-compose &> /dev/null && ! docker compose version &> /dev/null; then
    print_error "Docker Compose is not installed. Please install Docker Compose first."
    exit 1
fi

print_status "Docker and Docker Compose are installed"

# Check if Docker daemon is running
if ! docker info &> /dev/null; then
    print_error "Docker daemon is not running. Please start Docker."
    exit 1
fi

print_status "Docker daemon is running"

# Create data directories
print_info "Creating data directories..."
mkdir -p data/recordings data/exports data/backups data/logs
print_status "Data directories created"

# Choose environment
echo ""
echo "Choose environment to set up:"
echo "1) Development (with hot reload and Prisma Studio)"
echo "2) Production"
read -p "Enter choice (1 or 2): " env_choice

case $env_choice in
    1)
        ENV_TYPE="development"
        COMPOSE_FILE="docker-compose.dev.yml"
        ;;
    2)
        ENV_TYPE="production"
        COMPOSE_FILE="docker-compose.yml"
        print_warning "Production uses default password 'CHANGE_ME_IN_PRODUCTION'"
        print_warning "Set POSTGRES_PASSWORD environment variable for secure deployment:"
        echo "  export POSTGRES_PASSWORD=your_secure_password"
        echo ""
        read -p "Continue with default password? (y/N): " continue_choice
        if [[ ! "$continue_choice" =~ ^[Yy]$ ]]; then
            print_info "Set POSTGRES_PASSWORD and re-run this script."
            exit 0
        fi
        ;;
    *)
        print_error "Invalid choice. Exiting."
        exit 1
        ;;
esac

print_info "Setting up $ENV_TYPE environment..."

# Build Docker images
print_info "Building Docker images..."
docker-compose -f "$COMPOSE_FILE" build
print_status "Docker images built successfully"

# Start services
print_info "Starting services..."
docker-compose -f "$COMPOSE_FILE" up -d
print_status "Services started"

# Wait for database to be ready
print_info "Waiting for database to be ready..."
sleep 10

# Run database migrations
print_info "Running database migrations..."
if [ "$ENV_TYPE" = "development" ]; then
    docker-compose -f "$COMPOSE_FILE" exec vesticore-server npm run db:migrate:dev
else
    docker-compose -f "$COMPOSE_FILE" exec vesticore-server npm run db:migrate
fi
print_status "Database migrations completed"

# Generate Prisma client
print_info "Generating Prisma client..."
docker-compose -f "$COMPOSE_FILE" exec vesticore-server npm run db:generate
print_status "Prisma client generated"

echo ""
print_status "VestiCore Docker setup completed successfully!"
echo ""

if [ "$ENV_TYPE" = "development" ]; then
    print_info "Development environment is ready:"
    echo "  - Server: http://localhost:3000"
    echo "  - Health check: http://localhost:3000/api/health"
    echo "  - Prisma Studio: http://localhost:5555"
    echo "  - PostgreSQL: localhost:5433"
    echo ""
    print_info "Useful commands:"
    echo "  - View logs: docker-compose -f $COMPOSE_FILE logs -f"
    echo "  - Stop services: docker-compose -f $COMPOSE_FILE down"
    echo "  - Restart: docker-compose -f $COMPOSE_FILE restart"
else
    print_info "Production environment is ready:"
    echo "  - Server: http://localhost:3000"
    echo "  - Health check: http://localhost:3000/api/health"
    echo "  - PostgreSQL: localhost:5432"
    echo ""
    print_info "Useful commands:"
    echo "  - View logs: docker-compose logs -f"
    echo "  - Stop services: docker-compose down"
    echo "  - Restart: docker-compose restart"
fi

echo ""
print_info "To view service status: docker-compose -f $COMPOSE_FILE ps"
