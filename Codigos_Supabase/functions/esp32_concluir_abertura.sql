declare
    v_comando public.comandos%rowtype;
    v_novo_status_sessao public.status_sessao;
begin
    select *
    into v_comando
    from public.comandos
    where id = p_comando_id
      and dispositivo_id = p_dispositivo_id
    for update;

    if v_comando.id is null then
        raise exception 'Comando não encontrado para este dispositivo.';
    end if;

    if v_comando.status <> 'em_execucao' then
        raise exception 'Comando não está em execução. Status atual: %', v_comando.status;
    end if;

    if v_comando.tipo not in ('abrir_para_deposito', 'abrir_para_retirada') then
        raise exception 'Comando não é de abertura. Tipo atual: %', v_comando.tipo;
    end if;

    if v_comando.tipo = 'abrir_para_deposito' then
        v_novo_status_sessao := 'aguardando_deposito';
    else
        v_novo_status_sessao := 'aguardando_fechamento';
    end if;

    update public.comandos
    set status = 'concluido',
        tentativas = greatest(tentativas, p_tentativas),
        executado_em = now(),
        diagnostico = coalesce(p_diagnostico, '{}'::jsonb)
    where id = p_comando_id;

    update public.sessoes
    set status = v_novo_status_sessao
    where id = v_comando.sessao_id;

    update public.armarios
    set status = 'em_uso',
        estado_fisico = p_estado_fisico,
        ultimo_estado_fisico_em = now()
    where id = v_comando.armario_id;

    insert into public.eventos (
        armario_id,
        usuario_id,
        sessao_id,
        comando_id,
        dispositivo_id,
        tipo,
        descricao,
        origem,
        diagnostico
    )
    values (
        v_comando.armario_id,
        v_comando.usuario_id,
        v_comando.sessao_id,
        v_comando.id,
        v_comando.dispositivo_id,
        'abertura_concluida',
        'Abertura do armário concluída pelo ESP32.',
        'esp32',
        jsonb_build_object(
            'tentativas', p_tentativas,
            'estado_fisico', p_estado_fisico,
            'diagnostico', coalesce(p_diagnostico, '{}'::jsonb)
        )
    );

    return jsonb_build_object(
        'ok', true,
        'comando_id', p_comando_id,
        'status_comando', 'concluido',
        'status_sessao', v_novo_status_sessao,
        'status_armario', 'em_uso',
        'estado_fisico', p_estado_fisico
    );
end;
