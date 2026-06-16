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

    if v_comando.tipo <> 'cadastrar_biometria' then
        raise exception 'Comando não é de cadastro biométrico. Tipo atual: %', v_comando.tipo;
    end if;

    update public.comandos
    set diagnostico = coalesce(diagnostico, '{}'::jsonb)
        || jsonb_build_object(
            'etapa_biometria', p_etapa,
            'mensagem_usuario', p_mensagem,
            'atualizado_em', now(),
            'diagnostico_esp32', coalesce(p_diagnostico, '{}'::jsonb)
        ),
        atualizado_em = now()
    where id = p_comando_id;

    return jsonb_build_object(
        'ok', true,
        'comando_id', p_comando_id,
        'etapa_biometria', p_etapa,
        'mensagem_usuario', p_mensagem
    );
end;
