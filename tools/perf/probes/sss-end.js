({ ...window.__sssOff, prepassNow: !!s.prePassRenderer?.enabled, ssaoPrepass: s.postProcessRenderPipelineManager?.supportedPipelines?.map((p) => p.name) })
