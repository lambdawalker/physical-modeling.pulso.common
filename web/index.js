// SPDX-License-Identifier: MIT
import {WebAudioModule,WamNode} from './sdk/index.js';
import descriptor from './config.js';
import {createGui} from './ui.js';
const registrations=new WeakMap();
async function register(context) {
    if(!registrations.has(context))registrations.set(context,(async()=>{
        await WamNode.addModules(context,descriptor.identifier);
        await context.audioWorklet.addModule(new URL('./processor.js',import.meta.url));
        const response=await fetch(new URL('./engine.wasm',import.meta.url));
        if(!response.ok)throw Error('Cannot load instrument: '+response.status);
        return WebAssembly.compile(await response.arrayBuffer());
    })().catch(error=>{registrations.delete(context);throw error;}));
    return registrations.get(context);
}
export default class Pulso extends WebAudioModule {
    constructor(groupId,context) { super(groupId,context);Object.assign(this._descriptor,descriptor); }
    async initialize(state) {
        this.audioNode=await this.createAudioNode(state);this.initialized=true;return this;
    }
    async createAudioNode(state) {
        const compiled=await register(this.audioContext);
        const node=new WamNode(this,{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2],
            processorOptions:{compiled,useSab:false}});
        await new Promise((resolve,reject)=>{
            const timeout=setTimeout(()=>reject(Error("Instrument initialization timed out")),30000);
            const failed=e=>{if(e.data?.pulsoError)reject(Error(e.data.pulsoError));};
            node.port.addEventListener("message",failed);
            node.addEventListener("processorerror",()=>reject(Error("Audio processor failed")),{once:true});
            node._initialize().then(resolve,reject).finally(()=>{clearTimeout(timeout);node.port.removeEventListener("message",failed);});
        }).catch(error=>{node.destroy();throw error;});
        if(state)await node.setState(state);
        return node;
    }
    createGui() { return createGui(this); }
    destroyGui(gui) { gui?.dispose?.();gui?.remove(); }
}
