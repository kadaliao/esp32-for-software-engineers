-- GitHub 用 .md 路径；合并后的 EPUB / HTML 用章节标题锚点。
-- 仅处理 book/ 下已存在的章节，不猜测不存在的目标。
function Link(link)
  if link.target:match('^%a[%w+.-]*:') or link.target:match('^//') then
    return nil
  end
  local path, fragment = link.target:match('^([^#]+)%.md#?(.*)$')
  if not path then return nil end
  local filename = path:match('([^/]+)$') .. '.md'
  local source = io.open('book/' .. filename, 'r')
  if not source then return nil end
  local contents = source:read('*a')
  source:close()
  if fragment == '' then
    local chapter = pandoc.read(contents, 'markdown+smart')
    for _, block in ipairs(chapter.blocks) do
      if block.t == 'Header' and block.level == 1 then
        fragment = block.identifier
        break
      end
    end
  end
  if fragment ~= '' then link.target = '#' .. fragment end
  return link
end
