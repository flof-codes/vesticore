const { register } = require('tsconfig-paths');
const path = require('path');

register({
  baseUrl: path.join(__dirname, 'dist'),
  paths: {
    '@/*': ['*'],
    '@/config/*': ['config/*'],
    '@/models/*': ['models/*'],
    '@/routes/*': ['routes/*'],
    '@/services/*': ['services/*'],
    '@/utils/*': ['utils/*'],
    '@/types/*': ['types/*']
  }
});