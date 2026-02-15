# VestiCore Server - Docker Setup

Complete Docker configuration for VestiCore server with PostgreSQL database, supporting both development and production environments.

## 🚀 Quick Start

### Prerequisites

- Docker 20.10+ 
- Docker Compose 2.0+
- 4GB+ available RAM
- 10GB+ available disk space

### One-Command Setup

```bash
# Run the automated setup script
npm run docker:setup
```

This interactive script will:
- Check Docker installation
- Create data directories
- Set up environment files
- Build Docker images
- Start services
- Run database migrations

## 📋 Manual Setup

### 1. Start Services

The docker-compose files include sensible defaults - no manual configuration required for development.

### 2. Build and Start Services

**Development Environment** (with hot reload):
```bash
# Start development environment
npm run docker:dev

# Or build and start
npm run docker:dev:build
```

**Production Environment**:
```bash
# Start production environment
npm run docker:prod

# Or build and start
npm run docker:prod:build
```

## 🔧 Available Commands

### Docker Management
```bash
# Setup and initialization
npm run docker:setup          # Interactive setup script
npm run docker:build          # Build all images
npm run docker:health         # Run health checks

# Development environment
npm run docker:dev            # Start dev environment
npm run docker:dev:build      # Build and start dev environment

# Production environment
npm run docker:prod           # Start prod environment
npm run docker:prod:build     # Build and start prod environment

# Control
npm run docker:stop           # Stop all services
npm run docker:clean          # Stop and remove all data

# Monitoring
npm run docker:logs           # View all logs
npm run docker:logs:server    # View server logs only
npm run docker:logs:db        # View database logs only

# Access
npm run docker:shell          # Shell into server container
npm run docker:db:shell       # PostgreSQL shell
```

## 🏗️ Architecture Overview

### Services

#### Production Environment
```yaml
# PostgreSQL Database
postgres:
  - Image: postgres:15-alpine
  - Port: 5432
  - Database: vesticore
  - Persistent storage

# VestiCore Server
vesticore-server:
  - Custom build from Dockerfile
  - Port: 3000
  - Health checks enabled
  - Non-root user security
```

#### Development Environment
```yaml
# PostgreSQL Database (Dev)
postgres:
  - Image: postgres:15-alpine
  - Port: 5433 (different from prod)
  - Database: vesticore_dev

# VestiCore Server (Dev)
vesticore-server:
  - Custom build from Dockerfile.dev
  - Port: 3000
  - Hot reload with nodemon
  - Source code mounted

# Prisma Studio
prisma-studio:
  - Port: 5555
  - Database management UI
```

### Data Persistence

```
server/data/                   # Host directory
├── recordings/               # Recording files
├── exports/                  # CSV exports  
├── backups/                  # Database backups
└── logs/                     # Application logs
```

Mapped to `/app/data/` inside containers with proper permissions.

## 🔧 Configuration

### Environment Variables

The docker-compose files include sensible defaults that work out of the box.

#### Development (docker-compose.dev.yml defaults)
```bash
DATABASE_URL="postgresql://vesticore:dev_password@postgres:5432/vesticore_dev"
POSTGRES_PASSWORD="dev_password"
NODE_ENV="development"
PORT=3000
CORS_ORIGIN="*"
LOG_LEVEL="debug"
```

#### Production (docker-compose.yml defaults)
```bash
DATABASE_URL="postgresql://vesticore:CHANGE_ME_IN_PRODUCTION@postgres:5432/vesticore"
POSTGRES_PASSWORD="CHANGE_ME_IN_PRODUCTION"
NODE_ENV="production"
PORT=3000
CORS_ORIGIN="*"
LOG_LEVEL="info"
```

#### Overriding Defaults

To use custom passwords in production, set environment variables before running:

```bash
export POSTGRES_PASSWORD=your_secure_password_here
npm run docker:prod
```

### Security Considerations

**For Production:**
1. **Set secure password** via `POSTGRES_PASSWORD` environment variable
2. **Restrict CORS origins** to your domain
3. **Use HTTPS** with reverse proxy
4. **Regular backups** of database and data
5. **Monitor logs** for security issues

## 🔄 Development Workflow

### Hot Reload Development

1. **Start development environment:**
   ```bash
   npm run docker:dev
   ```

2. **Access services:**
   - Server: http://localhost:3000
   - Prisma Studio: http://localhost:5555
   - Health Check: http://localhost:3000/api/health

3. **Make code changes:**
   - Server automatically restarts with nodemon
   - Database schema changes require manual migration

4. **View logs:**
   ```bash
   npm run docker:logs:server
   ```

### Database Operations

```bash
# Generate Prisma client
docker-compose -f docker-compose.dev.yml exec vesticore-server npm run db:generate

# Run migrations
docker-compose -f docker-compose.dev.yml exec vesticore-server npm run db:migrate:dev

# Access database shell
npm run docker:db:shell

# Migrate existing data
docker-compose -f docker-compose.dev.yml exec vesticore-server npm run migrate:data
```

## 📊 Health Monitoring

### Automatic Health Checks

Both environments include health checks:
- **PostgreSQL**: `pg_isready` check every 30s
- **Server**: HTTP health endpoint check every 30s
- **Startup time**: 60s grace period for server

### Manual Health Check

```bash
# Run comprehensive health check
npm run docker:health
```

This checks:
- Container status
- Database connectivity
- Server health endpoint
- Data directory accessibility
- Resource usage
- Recent error logs

### Monitoring Commands

```bash
# View running containers
docker-compose ps

# View resource usage
docker stats

# View detailed logs
docker-compose logs --tail=100 vesticore-server

# Follow logs in real-time
npm run docker:logs
```

## 🛠️ Troubleshooting

### Common Issues

#### Container Won't Start
```bash
# Check container status
docker-compose ps

# View startup logs
docker-compose logs vesticore-server

# Check if ports are available
netstat -tulpn | grep :3000
```

#### Database Connection Failed
```bash
# Check PostgreSQL is running
docker-compose ps postgres

# Check database logs
npm run docker:logs:db

# Test connection manually
npm run docker:db:shell
```

#### Permission Denied on Data Directory
```bash
# Fix permissions (Linux/macOS)
sudo chown -R $USER:$USER data/

# For Docker Desktop on Windows, ensure drive sharing is enabled
```

#### Hot Reload Not Working
```bash
# Check if source code is properly mounted
docker-compose -f docker-compose.dev.yml exec vesticore-server ls -la /app

# Restart development environment
docker-compose -f docker-compose.dev.yml restart vesticore-server
```

### Recovery Procedures

#### Reset Development Environment
```bash
# Stop and remove all containers and data
npm run docker:clean

# Start fresh
npm run docker:setup
```

#### Backup Database
```bash
# Create backup
docker-compose exec postgres pg_dump -U vesticore vesticore > backup.sql

# Restore backup
docker-compose exec -T postgres psql -U vesticore vesticore < backup.sql
```

#### View Container Shell
```bash
# Access server container
npm run docker:shell

# Access as root (for debugging)
docker-compose exec --user root vesticore-server sh
```

## 🚀 Production Deployment

### Pre-deployment Checklist

- [ ] Set `POSTGRES_PASSWORD` environment variable with secure password
- [ ] Configure CORS origins appropriately (update docker-compose.yml)
- [ ] Set up reverse proxy (nginx/traefik)
- [ ] Configure SSL certificates
- [ ] Set up backup procedures
- [ ] Configure monitoring/logging
- [ ] Test health endpoints

### Production Commands

```bash
# Start production environment
npm run docker:prod

# View production logs
npm run docker:logs

# Health check
npm run docker:health

# Database backup
docker-compose exec postgres pg_dump -U vesticore vesticore > "backup-$(date +%Y%m%d).sql"
```

### Scaling Considerations

The current setup is designed for single-server deployment. For scaling:

1. **Database**: Use external PostgreSQL service
2. **Storage**: Use external file storage (S3, etc.)
3. **Load Balancing**: Add nginx/traefik reverse proxy
4. **Monitoring**: Add Prometheus/Grafana stack

## 📚 Additional Resources

### Useful Docker Commands

```bash
# Remove unused Docker resources
docker system prune -a

# View Docker resource usage
docker system df

# Update Docker images
docker-compose pull
docker-compose up --build

# Export/import data volumes
docker run --rm -v vesticore_postgres_data:/data -v $(pwd):/backup alpine tar czf /backup/postgres-backup.tar.gz -C /data .
```

### Logs and Debugging

```bash
# Follow all logs with timestamps
docker-compose logs -f -t

# View last 100 lines of server logs
docker-compose logs --tail=100 vesticore-server

# Export logs for analysis
docker-compose logs vesticore-server > server-logs.txt
```

## 🔐 Security Best Practices

1. **Network Security**:
   - Use Docker networks for container communication
   - Restrict external port exposure
   - Implement reverse proxy with SSL

2. **Container Security**:
   - Non-root user in containers
   - Minimal base images (Alpine)
   - Regular security updates

3. **Data Security**:
   - Encrypted volumes for sensitive data
   - Regular backup procedures
   - Database user permissions

4. **Access Control**:
   - Strong database passwords
   - API authentication (future enhancement)
   - Log monitoring and alerting

---

## 🆘 Support

For issues with Docker setup:

1. Check the troubleshooting section above
2. Run `npm run docker:health` for diagnostics
3. Review container logs with `npm run docker:logs`
4. Ensure Docker and Docker Compose are up to date

**Docker environment is ready for VestiCore development and production! 🐳**