const fs = require('fs');
const path = require('path');
const { Transform } = require('stream');
const { src, dest, series } = require('gulp');
const htmlmin = require('gulp-htmlmin');
const cleancss = require('gulp-clean-css');
const uglify = require('gulp-uglify');
const gzip = require('gulp-gzip');

const dataFolder = '../data';
const srcFolder = 'src';

function clean(done) {
    for (const file of fs.readdirSync(dataFolder)) {
        if (file.endsWith('.gz')) {
            fs.rmSync(dataFolder + '/' + file);
        }
    }
    done();
}

// Runs one file through a gulp plugin and returns the text
function minified(file, plugin) {
    return new Promise((resolve, reject) => {
        let text = '';
        src(file).on('error', reject)
            .pipe(plugin()).on('error', reject)
            .on('data', (result) => { text += result.contents.toString(); })
            .on('end', () => resolve(text));
    });
}

// Replaces images marked url(name.gif?embed) with the image itself
function embedImages(css) {
    return css.replace(/url\(\s*["']?([^)"']+)\?embed["']?\s*\)/g, (match, url) => {
        const image = fs.readFileSync(path.join(srcFolder, url));
        return 'url(data:image/' + path.extname(url).slice(1) + ';base64,' + image.toString('base64') + ')';
    });
}

// Puts the local scripts and stylesheets into the page itself. A file that isn't in src is left as a link.
async function inlineAssets(html) {
    const tags = /<script\s[^>]*?src="([^"]+)"[^>]*>\s*<\/script>|<link\s[^>]*?href="([^"]+)"[^>]*>/g;
    let page = '';
    let end = 0;
    for (const match of html.matchAll(tags)) {
        const [tag, script, link] = match;
        const url = script || link;
        const file = path.join(srcFolder, url);
        // The firmware serves theme.css, see buildfs_theme()
        const wanted = script || (/rel="stylesheet"/.test(tag) && url !== '/theme.css');
        if (!wanted || !url.startsWith('/') || url.startsWith('//') || !fs.existsSync(file)) {
            continue;
        }
        page += html.slice(end, match.index);
        page += script ? '<script>\n' + await minified(file, uglify) + '\n</script>'
                       : '<style>\n' + embedImages(await minified(file, cleancss)) + '\n</style>';
        end = match.index + tag.length;
    }
    return page + html.slice(end);
}

function inline() {
    return new Transform({
        objectMode: true,
        transform(file, encoding, done) {
            inlineAssets(file.contents.toString()).then((html) => {
                file.contents = Buffer.from(html);
                done(null, file);
            }, done);
        }
    });
}

function buildfs_inline() {
    return src(srcFolder + '/*.html')
        .pipe(inline())
        .pipe(htmlmin({
            collapseWhitespace: true,
            removeComments: true,
            minifyCSS: true,
            minifyJS: true
        }))
        .pipe(gzip())
        .pipe(dest(dataFolder));
}

// Linked rather than inlined, and built into the firmware, so that the pages and app.html share it and a
// clock that's only had its firmware updated gets it too
function buildfs_theme() {
    return src(srcFolder + '/theme.css')
        .pipe(cleancss())
        .pipe(gzip())
        .pipe(dest(dataFolder));
}

exports.clean = clean;
// Built into the firmware like the stylesheet. Gzipped like everything else here, though the PNGs barely shrink,
// so the firmware serves them all the same way.
function buildfs_icons() {
    // Not as text, which is gulp's default and mangles the PNGs
    return src([srcFolder + '/favicon.svg', srcFolder + '/favicon.png', srcFolder + '/apple-touch-icon.png'], { encoding: false })
        .pipe(gzip())
        .pipe(dest(dataFolder));
}

exports.default = series(clean, buildfs_inline, buildfs_theme, buildfs_icons);