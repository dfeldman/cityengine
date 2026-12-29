import { SourceMapConsumer } from 'source-map-js'
import { readFileSync } from 'node:fs'
const dir=process.argv[2]; const txt=readFileSync(process.argv[3],'utf8'); const cache={}
const con=f=>cache[f]??=new SourceMapConsumer(JSON.parse(readFileSync(`${dir}/${f}.map`,'utf8')))
console.log(txt.replace(/([\w.-]+\.js):(\d+):(\d+)/g,(m,f,l,c)=>{try{const o=con(f).originalPositionFor({line:+l,column:+c-1});return o.source?`${o.source.replace(/.*\/src\//,'').replace(/.*node_modules\//,'nm/')}:${o.line}${o.name?'('+o.name+')':''}`:m}catch{return m}}))
