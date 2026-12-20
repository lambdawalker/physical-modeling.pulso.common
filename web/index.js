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
class PulsoNode extends WamNode {
    constructor(...args){
        super(...args);this.editorRequests=new Map();this.editorSerial=0;
        this.port.addEventListener('message',event=>{
            const {pulsoReply,result,error}=event.data;
            const pending=this.editorRequests.get(pulsoReply);if(!pending)return;
            this.editorRequests.delete(pulsoReply);clearTimeout(pending.timer);
            if(error)pending.reject(Error(error));else pending.resolve(result);
        });
    }
    editorRequest(kind,data={}){
        if(this._destroyed)return Promise.reject(Error('Instrument closed'));
        const id=++this.editorSerial;
        return new Promise((resolve,reject)=>{
            const timer=setTimeout(()=>{this.editorRequests.delete(id);reject(Error('Editor request timed out'));},10000);
            this.editorRequests.set(id,{resolve,reject,timer});
            this.port.postMessage({pulsoRequest:true,id,kind,...data});
        });
    }
    destroy(){for(const p of this.editorRequests.values()){clearTimeout(p.timer);p.reject(Error('Instrument closed'));}this.editorRequests.clear();super.destroy();}
}
export default class Pulso extends WebAudioModule {
    constructor(groupId,context) { super(groupId,context);Object.assign(this._descriptor,descriptor); }
    async initialize(state) {
        this.audioNode=await this.createAudioNode(state);this.initialized=true;return this;
    }
    async createAudioNode(state) {
        const compiled=await register(this.audioContext);
        const node=new PulsoNode(this,{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2],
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
