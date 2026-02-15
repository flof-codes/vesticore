# Multi-stage Docker build for VestiCore Server
# Production-optimized build with minimal image size

# Stage 1: Build stage
FROM node:22-alpine AS builder

WORKDIR /app

# Copy package files
COPY package*.json ./

# Install all dependencies (including devDependencies for build)
RUN npm ci

# Copy source code
COPY . .

# Generate Prisma client
RUN npx prisma generate

# Build TypeScript
RUN npm run build

# Stage 2: Production stage
FROM node:22-alpine AS production

WORKDIR /app

# Install dumb-init for proper signal handling
RUN apk add --no-cache dumb-init

# Create non-root user for security
RUN addgroup -g 1001 -S nodejs && \
    adduser -S vesticore -u 1001

# Copy package files
COPY package*.json ./

# Install only production dependencies
RUN npm ci --only=production && npm cache clean --force

# Copy built application from builder stage
COPY --from=builder /app/node_modules/.prisma ./node_modules/.prisma
COPY --from=builder /app/prisma ./prisma
COPY --from=builder /app/dist ./dist

# Copy package.json and other necessary files
COPY --chown=vesticore:nodejs package*.json ./register-paths.js ./

# Copy entrypoint script
COPY --chown=vesticore:nodejs docker/entrypoint.sh /entrypoint.sh

# Create data directory with proper permissions
RUN mkdir -p /app/data/recordings /app/data/exports /app/data/backups /app/data/logs && \
    chown -R vesticore:nodejs /app/data

# Make entrypoint executable
RUN chmod +x /entrypoint.sh

# Switch to non-root user
USER vesticore

# Expose port
EXPOSE 3000

# Health check
HEALTHCHECK --interval=30s --timeout=3s --start-period=5s --retries=3 \
    CMD node -e "require('http').get('http://localhost:3000/api/health', (res) => { process.exit(res.statusCode === 200 ? 0 : 1) }).on('error', () => process.exit(1))"

# Use dumb-init to handle signals properly and run entrypoint script
ENTRYPOINT ["dumb-init", "--", "/entrypoint.sh"]