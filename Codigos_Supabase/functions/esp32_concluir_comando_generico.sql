declare
    v_comando public.comandos%rowtype;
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

    update public.comandos
    set status = 'concluido',
        executado_em = now(),
        diagnostico = coalesce(p_diagnostico, '{}'::jsonb)
    where id = p_comando_id;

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
        'comando_executado',
        'Comando genérico concluído pelo ESP32.',
        'esp32',
        coalesce(p_diagnostico, '{}'::jsonb)
    );

    return jsonb_build_object(
        'ok', true,
        'comando_id', p_comando_id,
        'status_comando', 'concluido'
    );
end;
